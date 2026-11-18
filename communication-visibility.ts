/**
 * Multi-Provider Agent Orchestration - Communication Visibility Layer
 *
 * This module provides real-time logging, monitoring, and visualization
 * of inter-agent communication in a multi-provider orchestration system.
 */

// ============================================================================
// Types
// ============================================================================

export interface AgentRef {
  id: string;
  role: string;
  provider: string;
  model: string;
  color?: string;  // UI color for this provider
}

export type MessageType =
  | "task-assignment"
  | "task-result"
  | "clarification-request"
  | "clarification-response"
  | "progress-update"
  | "conflict-detected"
  | "consensus-request"
  | "consensus-response"
  | "handoff"
  | "knowledge-share"
  | "error-report"
  | "user-visible-log"
  | "agent-spawn"
  | "agent-terminate"
  | "tool-call"
  | "tool-result";

export interface MessageMetadata {
  conversationId: string;
  parentMessageId?: string;
  priority: "low" | "normal" | "high" | "critical";
  tags: string[];
  visibility: "public" | "private" | "orchestrator-only";
  costEstimate?: number;  // Estimated cost in USD
  tokensUsed?: { input: number; output: number };
}

export interface AgentMessage {
  id: string;
  timestamp: number;
  from: AgentRef;
  to: AgentRef | "broadcast";
  type: MessageType;
  payload: unknown;
  metadata: MessageMetadata;
}

export interface CommunicationEvent {
  id: string;
  timestamp: Date;
  type: "agent-spawn" | "message-sent" | "message-received" | "task-start" | "task-complete" | "conflict" | "handoff" | "tool-call" | "tool-result";
  agents: AgentRef[];
  summary: string;
  details?: unknown;
  display: {
    icon: string;
    color: string;
    expandable: boolean;
  };
}

export interface TaskInfo {
  id: string;
  description: string;
  status: "pending" | "assigned" | "in-progress" | "completed" | "failed" | "cancelled";
  assignedAgents: AgentRef[];
  createdAt: Date;
  startedAt?: Date;
  completedAt?: Date;
  result?: unknown;
  cost: number;
  messages: string[];  // Message IDs
}

export interface AgentInstance {
  ref: AgentRef;
  status: "idle" | "busy" | "error" | "terminated";
  currentTask?: string;
  capabilities: string[];
  spawnedAt: Date;
  lastActivity: Date;
  messageCount: number;
  totalCost: number;
  totalTokens: { input: number; output: number };
}

export interface ProviderStatus {
  id: string;
  name: string;
  healthy: boolean;
  latencyMs: number;
  rateLimitRemaining: number;
  rateLimitReset: Date;
  modelsAvailable: string[];
  currentCost: number;
  hourlyCost: number;
}

// ============================================================================
// Provider Color Mapping
// ============================================================================

export const PROVIDER_COLORS: Record<string, string> = {
  claude: "#D97757",      // Anthropic orange
  openai: "#10A37F",      // OpenAI green
  gemini: "#4285F4",      // Google blue
  "anthropic-gateway": "#D97757",
  anthropic: "#D97757",
  default: "#888888",
};

export const MESSAGE_TYPE_ICONS: Record<MessageType, string> = {
  "task-assignment": "📋",
  "task-result": "✅",
  "clarification-request": "❓",
  "clarification-response": "💡",
  "progress-update": "📊",
  "conflict-detected": "⚠️",
  "consensus-request": "🗳️",
  "consensus-response": "✍️",
  "handoff": "🔄",
  "knowledge-share": "🧠",
  "error-report": "❌",
  "user-visible-log": "👁️",
  "agent-spawn": "🤖",
  "agent-terminate": "🛑",
  "tool-call": "🔧",
  "tool-result": "📤",
};

export const EVENT_TYPE_COLORS: Record<CommunicationEvent["type"], string> = {
  "agent-spawn": "#4CAF50",
  "message-sent": "#2196F3",
  "message-received": "#03A9F4",
  "task-start": "#FF9800",
  "task-complete": "#4CAF50",
  "conflict": "#F44336",
  "handoff": "#9C27B0",
  "tool-call": "#607D8B",
  "tool-result": "#795548",
};

// ============================================================================
// Communication Bus - Core Event System
// ============================================================================

type EventCallback = (event: CommunicationEvent) => void;
type MessageCallback = (message: AgentMessage) => void;

export class CommunicationBus {
  private subscribers: Set<EventCallback> = new Set();
  private messageSubscribers: Set<MessageCallback> = new Set();
  private history: CommunicationEvent[] = [];
  private messageHistory: AgentMessage[] = [];
  private maxHistorySize = 10000;
  private maxMessageHistorySize = 5000;

  subscribe(callback: EventCallback): () => void {
    this.subscribers.add(callback);
    return () => this.subscribers.delete(callback);
  }

  subscribeMessages(callback: MessageCallback): () => void {
    this.messageSubscribers.add(callback);
    return () => this.messageSubscribers.delete(callback);
  }

  emit(event: CommunicationEvent): void {
    this.history.push(event);
    if (this.history.length > this.maxHistorySize) {
      this.history.shift();
    }
    this.subscribers.forEach(cb => {
      try { cb(event); } catch (e) { console.error("Subscriber error:", e); }
    });
  }

  emitMessage(message: AgentMessage): void {
    this.messageHistory.push(message);
    if (this.messageHistory.length > this.maxMessageHistorySize) {
      this.messageHistory.shift();
    }
    this.messageSubscribers.forEach(cb => {
      try { cb(message); } catch (e) { console.error("Message subscriber error:", e); }
    });

    // Also emit as event for UI
    this.emit(this.messageToEvent(message));
  }

  private messageToEvent(message: AgentMessage): CommunicationEvent {
    const agents = [message.from, ...(message.to === "broadcast" ? [] : [message.to as AgentRef])];
    return {
      id: message.id,
      timestamp: new Date(message.timestamp),
      type: this.mapMessageTypeToEvent(message.type),
      agents,
      summary: this.generateSummary(message),
      details: message.payload,
      display: {
        icon: MESSAGE_TYPE_ICONS[message.type] || "💬",
        color: PROVIDER_COLORS[message.from.provider] || PROVIDER_COLORS.default,
        expandable: true,
      },
    };
  }

  private mapMessageTypeToEvent(type: MessageType): CommunicationEvent["type"] {
    const mapping: Record<MessageType, CommunicationEvent["type"]> = {
      "task-assignment": "task-start",
      "task-result": "task-complete",
      "clarification-request": "message-sent",
      "clarification-response": "message-received",
      "progress-update": "message-sent",
      "conflict-detected": "conflict",
      "consensus-request": "message-sent",
      "consensus-response": "message-received",
      "handoff": "handoff",
      "knowledge-share": "message-sent",
      "error-report": "message-sent",
      "user-visible-log": "message-sent",
      "agent-spawn": "agent-spawn",
      "agent-terminate": "agent-spawn", // reuse
      "tool-call": "tool-call",
      "tool-result": "tool-result",
    };
    return mapping[type] || "message-sent";
  }

  private generateSummary(message: AgentMessage): string {
    const from = `${message.from.role} (${message.from.provider}/${message.from.model})`;
    const to = message.to === "broadcast" ? "all agents" : `${(message.to as AgentRef).role}`;

    const typeLabels: Record<MessageType, string> = {
      "task-assignment": "assigned task",
      "task-result": "completed task",
      "clarification-request": "requested clarification",
      "clarification-response": "provided clarification",
      "progress-update": "updated progress",
      "conflict-detected": "detected conflict",
      "consensus-request": "requested consensus",
      "consensus-response": "voted",
      "handoff": "handed off to",
      "knowledge-share": "shared knowledge",
      "error-report": "reported error",
      "user-visible-log": "logged",
      "agent-spawn": "spawned",
      "agent-terminate": "terminated",
      "tool-call": "called tool",
      "tool-result": "returned tool result",
    };

    return `${from} ${typeLabels[message.type] || "sent message"} to ${to}`;
  }

  getHistory(filters?: {
    agentId?: string;
    type?: CommunicationEvent["type"];
    since?: Date;
    until?: Date;
    limit?: number;
  }): CommunicationEvent[] {
    let results = [...this.history].reverse(); // Most recent first

    if (filters?.agentId) {
      results = results.filter(e => e.agents.some(a => a.id === filters.agentId));
    }
    if (filters?.type) {
      results = results.filter(e => e.type === filters.type);
    }
    if (filters?.since) {
      results = results.filter(e => e.timestamp >= filters.since!);
    }
    if (filters?.until) {
      results = results.filter(e => e.timestamp <= filters.until!);
    }
    if (filters?.limit) {
      results = results.slice(0, filters.limit);
    }

    return results;
  }

  getMessageHistory(filters?: {
    conversationId?: string;
    fromAgent?: string;
    toAgent?: string;
    type?: MessageType;
    since?: Date;
    limit?: number;
  }): AgentMessage[] {
    let results = [...this.messageHistory].reverse();

    if (filters?.conversationId) {
      results = results.filter(m => m.metadata.conversationId === filters.conversationId);
    }
    if (filters?.fromAgent) {
      results = results.filter(m => m.from.id === filters.fromAgent);
    }
    if (filters?.toAgent) {
      results = results.filter(m => m.to !== "broadcast" && (m.to as AgentRef).id === filters.toAgent);
    }
    if (filters?.type) {
      results = results.filter(m => m.type === filters.type);
    }
    if (filters?.since) {
      results = results.filter(m => m.timestamp >= filters.since!.getTime());
    }
    if (filters?.limit) {
      results = results.slice(0, filters.limit);
    }

    return results;
  }

  getConversation(conversationId: string): AgentMessage[] {
    return this.getMessageHistory({ conversationId });
  }

  clear(): void {
    this.history = [];
    this.messageHistory = [];
  }

  setMaxHistorySize(size: number): void {
    this.maxHistorySize = size;
  }
}

// ============================================================================
// Agent Registry - Tracks all active agents
// ============================================================================

export class AgentRegistry {
  private agents: Map<string, AgentInstance> = new Map();
  private bus: CommunicationBus;

  constructor(bus: CommunicationBus) {
    this.bus = bus;
  }

  register(agent: Omit<AgentInstance, "spawnedAt" | "lastActivity" | "messageCount" | "totalCost" | "totalTokens">): AgentInstance {
    const instance: AgentInstance = {
      ...agent,
      spawnedAt: new Date(),
      lastActivity: new Date(),
      messageCount: 0,
      totalCost: 0,
      totalTokens: { input: 0, output: 0 },
    };
    this.agents.set(agent.ref.id, instance);

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "agent-spawn",
      agents: [agent.ref],
      summary: `Agent ${agent.ref.role} (${agent.ref.provider}/${agent.ref.model}) spawned`,
      display: {
        icon: "🤖",
        color: PROVIDER_COLORS[agent.ref.provider] || PROVIDER_COLORS.default,
        expandable: true,
      },
    });

    return instance;
  }

  unregister(agentId: string): boolean {
    const agent = this.agents.get(agentId);
    if (!agent) return false;

    this.agents.delete(agentId);

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "agent-spawn", // reuse for terminate
      agents: [agent.ref],
      summary: `Agent ${agent.ref.role} terminated`,
      display: {
        icon: "🛑",
        color: "#F44336",
        expandable: false,
      },
    });

    return true;
  }

  get(agentId: string): AgentInstance | undefined {
    return this.agents.get(agentId);
  }

  getAll(): AgentInstance[] {
    return Array.from(this.agents.values());
  }

  getByRole(role: string): AgentInstance[] {
    return this.getAll().filter(a => a.ref.role === role);
  }

  getByProvider(provider: string): AgentInstance[] {
    return this.getAll().filter(a => a.ref.provider === provider);
  }

  getAvailable(capabilities: string[]): AgentInstance[] {
    return this.getAll().filter(a =>
      a.status === "idle" &&
      capabilities.every(c => a.capabilities.includes(c))
    );
  }

  updateStatus(agentId: string, status: AgentInstance["status"], currentTask?: string): void {
    const agent = this.agents.get(agentId);
    if (agent) {
      agent.status = status;
      agent.currentTask = currentTask;
      agent.lastActivity = new Date();
    }
  }

  recordMessage(agentId: string, cost: number, tokens: { input: number; output: number }): void {
    const agent = this.agents.get(agentId);
    if (agent) {
      agent.messageCount++;
      agent.totalCost += cost;
      agent.totalTokens.input += tokens.input;
      agent.totalTokens.output += tokens.output;
      agent.lastActivity = new Date();
    }
  }

  getStats(): {
    total: number;
    byStatus: Record<string, number>;
    byProvider: Record<string, number>;
    byRole: Record<string, number>;
    totalCost: number;
    totalTokens: { input: number; output: number };
  } {
    const agents = this.getAll();
    return {
      total: agents.length,
      byStatus: agents.reduce((acc, a) => { acc[a.status] = (acc[a.status] || 0) + 1; return acc; }, {} as Record<string, number>),
      byProvider: agents.reduce((acc, a) => { acc[a.ref.provider] = (acc[a.ref.provider] || 0) + 1; return acc; }, {} as Record<string, number>),
      byRole: agents.reduce((acc, a) => { acc[a.ref.role] = (acc[a.ref.role] || 0) + 1; return acc; }, {} as Record<string, number>),
      totalCost: agents.reduce((sum, a) => sum + a.totalCost, 0),
      totalTokens: agents.reduce((sum, a) => ({
        input: sum.input + a.totalTokens.input,
        output: sum.output + a.totalTokens.output
      }), { input: 0, output: 0 }),
    };
  }
}

// ============================================================================
// Task Queue - Manages task delegation and tracking
// ============================================================================

export class TaskQueue {
  private tasks: Map<string, TaskInfo> = new Map();
  private bus: CommunicationBus;
  private registry: AgentRegistry;

  constructor(bus: CommunicationBus, registry: AgentRegistry) {
    this.bus = bus;
    this.registry = registry;
  }

  create(task: Omit<TaskInfo, "id" | "createdAt" | "messages" | "cost">): TaskInfo {
    const id = crypto.randomUUID();
    const taskInfo: TaskInfo = {
      ...task,
      id,
      createdAt: new Date(),
      messages: [],
      cost: 0,
    };
    this.tasks.set(id, taskInfo);
    return taskInfo;
  }

  assign(taskId: string, agents: AgentRef[]): boolean {
    const task = this.tasks.get(taskId);
    if (!task) return false;

    task.status = "assigned";
    task.assignedAgents = agents;
    task.startedAt = new Date();

    // Update agent statuses
    for (const agent of agents) {
      this.registry.updateStatus(agent.id, "busy", taskId);
    }

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "task-start",
      agents,
      summary: `Task "${task.description}" assigned to ${agents.map(a => a.role).join(", ")}`,
      details: { taskId, description: task.description },
      display: {
        icon: "📋",
        color: "#FF9800",
        expandable: true,
      },
    });

    return true;
  }

  complete(taskId: string, result: unknown, cost: number): boolean {
    const task = this.tasks.get(taskId);
    if (!task) return false;

    task.status = "completed";
    task.completedAt = new Date();
    task.result = result;
    task.cost = cost;

    // Update agent statuses
    for (const agent of task.assignedAgents) {
      this.registry.updateStatus(agent.id, "idle");
    }

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "task-complete",
      agents: task.assignedAgents,
      summary: `Task "${task.description}" completed by ${task.assignedAgents.map(a => a.role).join(", ")}`,
      details: { taskId, result, cost },
      display: {
        icon: "✅",
        color: "#4CAF50",
        expandable: true,
      },
    });

    return true;
  }

  fail(taskId: string, error: Error): boolean {
    const task = this.tasks.get(taskId);
    if (!task) return false;

    task.status = "failed";
    task.completedAt = new Date();

    for (const agent of task.assignedAgents) {
      this.registry.updateStatus(agent.id, "error");
    }

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "task-complete",
      agents: task.assignedAgents,
      summary: `Task "${task.description}" failed: ${error.message}`,
      details: { taskId, error: error.message, stack: error.stack },
      display: {
        icon: "❌",
        color: "#F44336",
        expandable: true,
      },
    });

    return true;
  }

  get(taskId: string): TaskInfo | undefined {
    return this.tasks.get(taskId);
  }

  getAll(): TaskInfo[] {
    return Array.from(this.tasks.values());
  }

  getByStatus(status: TaskInfo["status"]): TaskInfo[] {
    return this.getAll().filter(t => t.status === status);
  }

  getByAgent(agentId: string): TaskInfo[] {
    return this.getAll().filter(t => t.assignedAgents.some(a => a.id === agentId));
  }
}

// ============================================================================
// Provider Manager - Tracks provider health and costs
// ============================================================================

export class ProviderManager {
  private providers: Map<string, ProviderStatus> = new Map();
  private bus: CommunicationBus;

  constructor(bus: CommunicationBus) {
    this.bus = bus;
  }

  register(provider: Omit<ProviderStatus, "healthy" | "latencyMs" | "rateLimitRemaining" | "rateLimitReset" | "currentCost" | "hourlyCost">): void {
    this.providers.set(provider.id, {
      ...provider,
      healthy: true,
      latencyMs: 0,
      rateLimitRemaining: 1000,
      rateLimitReset: new Date(Date.now() + 3600000),
      currentCost: 0,
      hourlyCost: 0,
    });
  }

  updateStatus(providerId: string, updates: Partial<ProviderStatus>): void {
    const provider = this.providers.get(providerId);
    if (provider) {
      Object.assign(provider, updates);
    }
  }

  recordRequest(providerId: string, latencyMs: number, cost: number, tokens: { input: number; output: number }): void {
    const provider = this.providers.get(providerId);
    if (provider) {
      provider.latencyMs = Math.round((provider.latencyMs + latencyMs) / 2); // Simple moving average
      provider.currentCost += cost;
      provider.hourlyCost += cost;
    }
  }

  get(providerId: string): ProviderStatus | undefined {
    return this.providers.get(providerId);
  }

  getAll(): ProviderStatus[] {
    return Array.from(this.providers.values());
  }

  getHealthy(): ProviderStatus[] {
    return this.getAll().filter(p => p.healthy);
  }
}

// ============================================================================
// Orchestrator - Main coordination class
// ============================================================================

export interface OrchestrationConfig {
  providers: Array<{
    id: string;
    name: string;
    type: string;
    auth: { type: string; envVar?: string };
    baseUrl: string;
    models: Array<{
      id: string;
      contextWindow: number;
      maxOutput: number;
      capabilities: string[];
      costPer1k: { input: number; output: number };
    }>;
  }>;
  agents: {
    core: Array<{
      id: string;
      role: string;
      provider: string;
      model: string;
      capabilities: string[];
      systemPrompt: string;
    }>;
    specialists: Array<{
      id: string;
      role: string;
      provider: string;
      model: string;
      capabilities: string[];
      systemPrompt: string;
      trigger: string;
    }>;
  };
  routing: Record<string, { primary: string; fallback: string }>;
  conflictResolution: {
    strategy: "consensus" | "orchestrator-decides" | "weighted-vote";
    maxRounds: number;
    timeoutMs: number;
  };
  communication: {
    logLevel: "minimal" | "normal" | "verbose";
    retainHistory: number;
    realtimeUpdates: boolean;
    userVisible: boolean;
    summaryIntervalMs: number;
  };
  costControl: {
    maxCostPerTask: number;
    maxCostPerHour: number;
    preferCheaper: boolean;
    trackUsage: boolean;
  };
  mcp: {
    enabled: boolean;
    servers: Array<{
      name: string;
      command?: string;
      args?: string[];
      type?: string;
      url?: string;
      env?: Record<string, string>;
    }>;
  };
}

export class MultiProviderOrchestrator {
  public readonly bus: CommunicationBus;
  public readonly registry: AgentRegistry;
  public readonly taskQueue: TaskQueue;
  public readonly providers: ProviderManager;
  private config: OrchestrationConfig;
  private running = false;
  private summaryInterval?: NodeJS.Timeout;

  constructor(config: OrchestrationConfig) {
    this.config = config;
    this.bus = new CommunicationBus();
    this.registry = new AgentRegistry(this.bus);
    this.taskQueue = new TaskQueue(this.bus, this.registry);
    this.providers = new ProviderManager(this.bus);

    this.initializeProviders();
  }

  private initializeProviders(): void {
    for (const provider of this.config.providers) {
      this.providers.register({
        id: provider.id,
        name: provider.name,
        modelsAvailable: provider.models.map(m => m.id),
      });
    }
  }

  async start(): Promise<void> {
    if (this.running) return;
    this.running = true;

    // Spawn core agents
    for (const agentDef of this.config.agents.core) {
      this.spawnAgent(agentDef);
    }

    // Start summary interval
    if (this.config.communication.realtimeUpdates) {
      this.summaryInterval = setInterval(() => {
        this.emitSummary();
      }, this.config.communication.summaryIntervalMs);
    }

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "agent-spawn",
      agents: [],
      summary: "Multi-provider orchestrator started",
      display: { icon: "🚀", color: "#4CAF50", expandable: false },
    });
  }

  async stop(): Promise<void> {
    if (!this.running) return;
    this.running = false;

    if (this.summaryInterval) {
      clearInterval(this.summaryInterval);
    }

    // Terminate all agents
    for (const agent of this.registry.getAll()) {
      this.registry.unregister(agent.ref.id);
    }

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "agent-spawn",
      agents: [],
      summary: "Multi-provider orchestrator stopped",
      display: { icon: "🛑", color: "#F44336", expandable: false },
    });
  }

  private spawnAgent(def: typeof this.config.agents.core[0]): AgentInstance {
    const providerColor = PROVIDER_COLORS[def.provider] || PROVIDER_COLORS.default;
    return this.registry.register({
      ref: {
        id: def.id,
        role: def.role,
        provider: def.provider,
        model: def.model,
        color: providerColor,
      },
      status: "idle",
      capabilities: def.capabilities,
    });
  }

  async delegateTask(description: string, requirements: {
    capabilities: string[];
    maxAgents?: number;
    preferredProviders?: string[];
    priority?: "low" | "normal" | "high" | "critical";
  }): Promise<{ taskId: string; assignedAgents: AgentRef[] }> {
    // Create task
    const task = this.taskQueue.create({
      description,
      status: "pending",
      assignedAgents: [],
      cost: 0,
    });

    // Select agents
    const assignedAgents = this.selectAgents(requirements);

    // Assign task
    this.taskQueue.assign(task.id, assignedAgents);

    // Send task assignment messages
    const conversationId = crypto.randomUUID();
    for (const agent of assignedAgents) {
      const message: AgentMessage = {
        id: crypto.randomUUID(),
        timestamp: Date.now(),
        from: { id: "orchestrator", role: "orchestrator", provider: "system", model: "system" },
        to: agent,
        type: "task-assignment",
        payload: { taskId: task.id, description, requirements },
        metadata: {
          conversationId,
          priority: requirements.priority || "normal",
          tags: requirements.capabilities,
          visibility: "public",
        },
      };
      this.bus.emitMessage(message);
      this.registry.recordMessage(agent.id, 0, { input: 0, output: 0 });
    }

    return { taskId: task.id, assignedAgents };
  }

  private selectAgents(requirements: {
    capabilities: string[];
    maxAgents?: number;
    preferredProviders?: string[];
  }): AgentRef[] {
    let candidates = this.registry.getAvailable(requirements.capabilities);

    // Filter by preferred providers
    if (requirements.preferredProviders?.length) {
      candidates = candidates.filter(a => requirements.preferredProviders!.includes(a.ref.provider));
    }

    // Sort by score (capability match, provider diversity, load)
    candidates.sort((a, b) => this.scoreAgent(b, requirements) - this.scoreAgent(a, requirements));

    return candidates.slice(0, requirements.maxAgents || 3).map(a => a.ref);
  }

  private scoreAgent(agent: AgentInstance, requirements: {
    capabilities: string[];
    preferredProviders?: string[];
  }): number {
    let score = 0;

    // Capability match
    score += requirements.capabilities.filter(c => agent.capabilities.includes(c)).length * 10;

    // Provider diversity bonus
    const otherAgents = this.registry.getAll().filter(a => a.ref.id !== agent.ref.id);
    const providerCounts = otherAgents.reduce((acc, a) => {
      acc[a.ref.provider] = (acc[a.ref.provider] || 0) + 1;
      return acc;
    }, {} as Record<string, number>);
    const currentProviderCount = providerCounts[agent.ref.provider] || 0;
    score += Math.max(0, 5 - currentProviderCount) * 2; // Prefer less used providers

    // Preferred provider bonus
    if (requirements.preferredProviders?.includes(agent.ref.provider)) {
      score += 20;
    }

    // Load factor (prefer idle agents)
    if (agent.status === "idle") score += 10;

    // Cost efficiency (prefer cheaper models for simple tasks)
    // This would need model cost data - simplified here

    return score;
  }

  async sendMessage(message: Omit<AgentMessage, "id" | "timestamp">): Promise<string> {
    const fullMessage: AgentMessage = {
      ...message,
      id: crypto.randomUUID(),
      timestamp: Date.now(),
    };
    this.bus.emitMessage(fullMessage);

    // Record for sender
    if (message.from.id !== "orchestrator") {
      this.registry.recordMessage(message.from.id, 0, { input: 0, output: 0 });
    }

    return fullMessage.id;
  }

  private emitSummary(): void {
    const stats = this.registry.getStats();
    const providerStats = this.providers.getAll();

    this.bus.emit({
      id: crypto.randomUUID(),
      timestamp: new Date(),
      type: "message-sent",
      agents: [],
      summary: `System status: ${stats.total} agents (${stats.byStatus.idle || 0} idle, ${stats.byStatus.busy || 0} busy), $${stats.totalCost.toFixed(4)} total cost`,
      details: { stats, providers: providerStats },
      display: { icon: "📊", color: "#2196F3", expandable: true },
    });
  }

  getStatus(): {
    running: boolean;
    agents: AgentInstance[];
    tasks: TaskInfo[];
    providers: ProviderStatus[];
    stats: ReturnType<AgentRegistry["getStats"]>;
  } {
    return {
      running: this.running,
      agents: this.registry.getAll(),
      tasks: this.taskQueue.getAll(),
      providers: this.providers.getAll(),
      stats: this.registry.getStats(),
    };
  }
}

// ============================================================================
// React/JSX Components for UI (if using in a web dashboard)
// ============================================================================

/*
// Example React component for communication dashboard
import React, { useState, useEffect } from 'react';
import { CommunicationBus, CommunicationEvent, AgentRef } from './communication';

interface CommunicationDashboardProps {
  bus: CommunicationBus;
}

export const CommunicationDashboard: React.FC<CommunicationDashboardProps> = ({ bus }) => {
  const [events, setEvents] = useState<CommunicationEvent[]>([]);
  const [filter, setFilter] = useState<{ agentId?: string; type?: string }>({});

  useEffect(() => {
    const unsubscribe = bus.subscribe(event => {
      setEvents(prev => [event, ...prev].slice(0, 1000));
    });
    // Initial load
    setEvents(bus.getHistory({ limit: 100 }));
    return unsubscribe;
  }, [bus]);

  const filteredEvents = events.filter(e => {
    if (filter.agentId && !e.agents.some(a => a.id === filter.agentId)) return false;
    if (filter.type && e.type !== filter.type) return false;
    return true;
  });

  const agents = [...new Set(events.flatMap(e => e.agents.map(a => a.id)))];

  return (
    <div style={{ display: 'flex', flexDirection: 'column', height: '100vh' }}>
      <div style={{ padding: '1rem', borderBottom: '1px solid #eee', display: 'flex', gap: '1rem', flexWrap: 'wrap' }}>
        <select
          value={filter.agentId || ''}
          onChange={e => setFilter({ ...filter, agentId: e.target.value || undefined })}
          style={{ padding: '0.5rem' }}
        >
          <option value="">All Agents</option>
          {agents.map(id => <option key={id} value={id}>{id}</option>)}
        </select>
        <select
          value={filter.type || ''}
          onChange={e => setFilter({ ...filter, type: e.target.value || undefined })}
          style={{ padding: '0.5rem' }}
        >
          <option value="">All Types</option>
          <option value="agent-spawn">Agent Spawn</option>
          <option value="task-start">Task Start</option>
          <option value="task-complete">Task Complete</option>
          <option value="conflict">Conflict</option>
          <option value="handoff">Handoff</option>
          <option value="message-sent">Message Sent</option>
          <option value="message-received">Message Received</option>
        </select>
      </div>
      <div style={{ flex: 1, overflow: 'auto', padding: '1rem' }}>
        {filteredEvents.map(event => (
          <CommunicationEventItem key={event.id} event={event} />
        ))}
      </div>
    </div>
  );
};

const CommunicationEventItem: React.FC<{ event: CommunicationEvent }> = ({ event }) => {
  const [expanded, setExpanded] = useState(false);

  return (
    <div
      style={{
        borderLeft: `4px solid ${event.display.color}`,
        padding: '0.75rem',
        marginBottom: '0.5rem',
        background: '#fafafa',
        borderRadius: '0 4px 4px 0',
        cursor: event.display.expandable ? 'pointer' : 'default'
      }}
      onClick={() => event.display.expandable && setExpanded(!expanded)}
    >
      <div style={{ display: 'flex', alignItems: 'center', gap: '0.5rem' }}>
        <span style={{ fontSize: '1.2rem' }}>{event.display.icon}</span>
        <span style={{ color: '#666', fontSize: '0.85rem' }}>
          {event.timestamp.toLocaleTimeString()}
        </span>
        <strong>{event.summary}</strong>
      </div>
      {expanded && event.details && (
        <details style={{ marginTop: '0.5rem', marginLeft: '2rem' }}>
          <summary>Show details</summary>
          <pre style={{ background: '#f5f5f5', padding: '0.5rem', borderRadius: '4px', fontSize: '0.8rem', overflow: 'auto' }}>
            {JSON.stringify(event.details, null, 2)}
          </pre>
        </details>
      )}
    </div>
  );
};
*/

// ============================================================================
// Utility Functions
// ============================================================================

export function generateId(): string {
  return crypto.randomUUID();
}

export function formatCost(cost: number): string {
  if (cost < 0.01) return `$${(cost * 1000).toFixed(2)}m`;
  if (cost < 1) return `$${cost.toFixed(4)}`;
  return `$${cost.toFixed(2)}`;
}

export function formatTokens(tokens: { input: number; output: number }): string {
  const format = (n: number) => n >= 1000 ? `${(n / 1000).toFixed(1)}k` : n.toString();
  return `${format(tokens.input)} in / ${format(tokens.output)} out`;
}

export function getProviderColor(provider: string): string {
  return PROVIDER_COLORS[provider] || PROVIDER_COLORS.default;
}

// ============================================================================
// Export all
// ============================================================================

export default {
  CommunicationBus,
  AgentRegistry,
  TaskQueue,
  ProviderManager,
  MultiProviderOrchestrator,
  PROVIDER_COLORS,
  MESSAGE_TYPE_ICONS,
  EVENT_TYPE_COLORS,
  generateId,
  formatCost,
  formatTokens,
  getProviderColor,
};