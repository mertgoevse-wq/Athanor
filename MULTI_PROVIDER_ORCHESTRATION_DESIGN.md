# Multi-Provider Agent Orchestration System Design

## Overview

This document describes a system for orchestrating multiple AI providers (Claude, GPT, Gemini, etc.) simultaneously within a single project, with visible inter-agent communication.

## Current State Analysis

### MCP Connections Found
- **Global `.claude/settings.json`**: No MCP servers configured
- **Project `Athanor`**: No `.claude` directory exists
- **Claude Desktop Config** (`%APPDATA%\Claude\claude_desktop_config.json`): 3 **disabled** MCP servers:
  - `blender` - Custom socket connection to Blender (port 9876)
  - `blender-2` - `mcp-for-blender` via uvx
  - `tradeora` - TradeOra MCP server (Python module)

### Plugin Ecosystem
- 170+ plugins installed across multiple marketplaces
- Many plugins have `.mcp.json` definitions but are not active
- `mcp-needs-auth-cache.json` shows auth-required plugins

---

## Architecture Design

### 1. Provider Abstraction Layer

```typescript
// Core provider interface
interface AIProvider {
  id: string;                    // e.g., "claude", "openai", "gemini", "anthropic-gateway"
  name: string;                  // Human-readable name
  models: ModelConfig[];         // Available models
  capabilities: ProviderCapabilities;
  auth: AuthConfig;
  rateLimits: RateLimitConfig;
}

interface ModelConfig {
  id: string;                    // e.g., "claude-opus-5", "gpt-6-astra", "gemini-3.8-flash-high"
  provider: string;              // Provider ID
  capabilities: ModelCapabilities;
  costPer1kTokens: { input: number; output: number };
  maxTokens: number;
  contextWindow: number;
}
```

### 2. Agent Definition & Role Distribution

```yaml
# agent-registry.yaml
agents:
  # Core orchestration agents
  - id: "orchestrator"
    role: "project-orchestrator"
    provider: "claude"
    model: "claude-opus-5"
    capabilities: ["planning", "delegation", "synthesis", "conflict-resolution"]
    systemPrompt: |
      You are the project orchestrator. Break down tasks, delegate to specialists,
      monitor progress, resolve conflicts, and synthesize results.

  - id: "architect"
    role: "system-architect"
    provider: "openai"
    model: "gpt-6-astra"
    capabilities: ["architecture", "design-patterns", "tech-decisions"]
    systemPrompt: |
      You are the system architect. Design scalable architectures, choose patterns,
      make technology decisions, create ADRs.

  - id: "coder-claude"
    role: "implementation-specialist"
    provider: "claude"
    model: "claude-sonnet-5"
    capabilities: ["coding", "refactoring", "testing", "debugging"]
    systemPrompt: |
      You are a senior implementation specialist. Write clean, tested code.
      Follow project conventions. Validate with lint/type-check/test.

  - id: "coder-gemini"
    role: "implementation-specialist"
    provider: "gemini"
    model: "gemini-3.8-flash-high"
    capabilities: ["coding", "refactoring", "large-context", "multi-file"]
    systemPrompt: |
      You are an implementation specialist optimized for large contexts.
      Handle multi-file changes, large refactors, boilerplate generation.

  - id: "reviewer-security"
    role: "security-reviewer"
    provider: "claude"
    model: "claude-opus-5"
    capabilities: ["security-audit", "threat-modeling", "vulnerability-detection"]
    systemPrompt: |
      You are a security engineer. Find vulnerabilities, model threats,
      recommend hardening. Think like an attacker.

  - id: "reviewer-performance"
    role: "performance-reviewer"
    provider: "openai"
    model: "gpt-6-astra"
    capabilities: ["performance-analysis", "optimization", "profiling"]
    systemPrompt: |
      You are a performance engineer. Identify bottlenecks, optimize algorithms,
      recommend caching strategies, analyze complexity.

  - id: "test-engineer"
    role: "test-engineer"
    provider: "gemini"
    model: "gemini-3.8-flash-high"
    capabilities: ["test-design", "test-generation", "coverage-analysis", "e2e-testing"]
    systemPrompt: |
      You are a test engineer. Design comprehensive test strategies,
      generate unit/integration/e2e tests, analyze coverage gaps.

  - id: "documenter"
    role: "technical-writer"
    provider: "claude"
    model: "claude-haiku-5"
    capabilities: ["documentation", "adr-writing", "api-docs", "guides"]
    systemPrompt: |
      You are a technical writer. Create clear documentation, ADRs,
      API references, user guides. Keep docs in sync with code.

  # Specialist agents (spawned on demand)
  - id: "frontend-specialist"
    role: "frontend-developer"
    provider: "claude"
    model: "claude-sonnet-5"
    capabilities: ["react", "vue", "css", "accessibility", "performance"]
    trigger: "frontend-task"

  - id: "backend-specialist"
    role: "backend-developer"
    provider: "openai"
    model: "gpt-6-astra"
    capabilities: ["api-design", "database", "microservices", "devops"]
    trigger: "backend-task"

  - id: "data-scientist"
    role: "data-specialist"
    provider: "gemini"
    model: "gemini-3.8-flash-high"
    capabilities: ["ml", "analytics", "visualization", "pipelines"]
    trigger: "data-task"
```

### 3. Communication Protocol

```typescript
// Inter-agent message format
interface AgentMessage {
  id: string;                    // UUID
  timestamp: number;             // Unix ms
  from: AgentRef;                // Sender
  to: AgentRef | "broadcast";    // Recipient(s)
  type: MessageType;
  payload: unknown;
  metadata: MessageMetadata;
}

type MessageType =
  | "task-assignment"      // Orchestrator → Specialist: "Do X"
  | "task-result"          // Specialist → Orchestrator: "Done, here's output"
  | "clarification-request" // Specialist → Orchestrator/Other: "Need info on X"
  | "clarification-response"// Orchestrator/Other → Specialist: "Here's info"
  | "progress-update"      // Specialist → Orchestrator: "X% done, status"
  | "conflict-detected"    // Any → Orchestrator: "Conflict with agent Y on Z"
  | "consensus-request"    // Orchestrator → Multiple: "Vote on approach"
  | "consensus-response"   // Specialist → Orchestrator: "Vote: approve/reject"
  | "handoff"              // Specialist A → Specialist B: "Take over X"
  | "knowledge-share"      // Any → Broadcast: "Learned X, might be useful"
  | "error-report"         // Any → Orchestrator: "Failed: X, reason Y"
  | "user-visible-log";    // System → User: "Agent X did Y"

interface AgentRef {
  id: string;
  role: string;
  provider: string;
  model: string;
}

interface MessageMetadata {
  conversationId: string;      // Groups related messages
  parentMessageId?: string;    // For threaded conversations
  priority: "low" | "normal" | "high" | "critical";
  tags: string[];              // e.g., ["frontend", "auth", "urgent"]
  visibility: "public" | "private" | "orchestrator-only";
}
```

### 4. Communication Visibility Layer

```typescript
// User-facing communication dashboard
interface CommunicationEvent {
  id: string;
  timestamp: Date;
  type: "agent-spawn" | "message-sent" | "message-received" | "task-start" | "task-complete" | "conflict" | "handoff";
  agents: AgentRef[];
  summary: string;
  details?: unknown;
  // For UI rendering
  display: {
    icon: string;
    color: string;           // Provider color coding
    expandable: boolean;     // Can user click to see full message?
  };
}

// Real-time event stream for UI
class CommunicationBus {
  private subscribers: Set<(event: CommunicationEvent) => void> = new Set();
  private history: CommunicationEvent[] = [];

  subscribe(callback: (event: CommunicationEvent) => void): () => void {
    this.subscribers.add(callback);
    return () => this.subscribers.delete(callback);
  }

  emit(event: CommunicationEvent): void {
    this.history.push(event);
    // Keep last 1000 events
    if (this.history.length > 1000) this.history.shift();
    this.subscribers.forEach(cb => cb(event));
  }

  getHistory(filters?: { agentId?: string; type?: string; since?: Date }): CommunicationEvent[] {
    return this.history.filter(e => {
      if (filters?.agentId && !e.agents.some(a => a.id === filters.agentId)) return false;
      if (filters?.type && e.type !== filters.type) return false;
      if (filters?.since && e.timestamp < filters.since) return false;
      return true;
    });
  }
}
```

### 5. Orchestration Engine

```typescript
// Main orchestration logic
class MultiProviderOrchestrator {
  private providers: Map<string, AIProvider> = new Map();
  private agents: Map<string, AgentInstance> = new Map();
  private bus: CommunicationBus;
  private taskQueue: TaskQueue;
  private registry: AgentRegistry;

  async initialize(config: OrchestrationConfig): Promise<void> {
    // 1. Load provider configs
    for (const providerConfig of config.providers) {
      const provider = await this.createProvider(providerConfig);
      this.providers.set(provider.id, provider);
    }

    // 2. Spawn core agents
    for (const agentDef of config.agents.core) {
      await this.spawnAgent(agentDef);
    }

    // 3. Start message processing loop
    this.startMessageLoop();
  }

  async delegateTask(task: Task): Promise<TaskResult> {
    // 1. Analyze task requirements
    const requirements = this.analyzeTask(task);

    // 2. Select best agent(s) based on:
    //    - Required capabilities
    //    - Provider/model strengths
    //    - Current load
    //    - Cost optimization
    const assignedAgents = this.selectAgents(requirements);

    // 3. Create task assignment messages
    for (const agent of assignedAgents) {
      await this.bus.emit({
        type: "task-assignment",
        from: { id: "orchestrator", role: "orchestrator", provider: "system", model: "system" },
        to: agent.ref,
        payload: { task, requirements, context: await this.getContext(task) },
        // ... metadata
      });
    }

    // 4. Monitor and aggregate results
    return this.awaitResults(task.id, assignedAgents);
  }

  private selectAgents(requirements: TaskRequirements): AgentInstance[] {
    // Multi-criteria selection
    return this.registry.getAll()
      .filter(agent => this.matchesRequirements(agent, requirements))
      .sort((a, b) => this.scoreAgent(b, requirements) - this.scoreAgent(a, requirements))
      .slice(0, requirements.maxAgents || 3);
  }

  private scoreAgent(agent: AgentInstance, requirements: TaskRequirements): number {
    let score = 0;
    // Capability match
    score += requirements.capabilities.filter(c => agent.capabilities.includes(c)).length * 10;
    // Provider diversity bonus (prefer different providers)
    // Cost efficiency
    // Current load (prefer less busy)
    // Model suitability for task type
    return score;
  }
}
```

---

## Configuration Files

### 1. Provider Configuration (`providers.yaml`)

```yaml
providers:
  - id: "claude"
    name: "Anthropic Claude"
    type: "anthropic"
    auth:
      type: "api-key"
      envVar: "ANTHROPIC_API_KEY"
    baseUrl: "https://api.anthropic.com"
    models:
      - id: "claude-opus-5"
        contextWindow: 200000
        maxOutput: 8192
        capabilities: ["reasoning", "coding", "analysis", "creative"]
        costPer1k: { input: 15.00, output: 75.00 }
      - id: "claude-sonnet-5"
        contextWindow: 200000
        maxOutput: 8192
        capabilities: ["coding", "analysis", "general"]
        costPer1k: { input: 3.00, output: 15.00 }
      - id: "claude-haiku-5"
        contextWindow: 200000
        maxOutput: 8192
        capabilities: ["fast-coding", "simple-tasks", "summarization"]
        costPer1k: { input: 0.25, output: 1.25 }

  - id: "openai"
    name: "OpenAI"
    type: "openai"
    auth:
      type: "api-key"
      envVar: "OPENAI_API_KEY"
    baseUrl: "https://api.openai.com/v1"
    models:
      - id: "gpt-6-astra"
        contextWindow: 128000
        maxOutput: 16384
        capabilities: ["reasoning", "architecture", "complex-coding"]
        costPer1k: { input: 10.00, output: 30.00 }
      - id: "gpt-5-turbo"
        contextWindow: 128000
        maxOutput: 16384
        capabilities: ["coding", "general", "fast"]
        costPer1k: { input: 1.00, output: 3.00 }

  - id: "gemini"
    name: "Google Gemini"
    type: "gemini"
    auth:
      type: "api-key"
      envVar: "GEMINI_API_KEY"
    baseUrl: "https://generativelanguage.googleapis.com"
    models:
      - id: "gemini-3.8-flash-high"
        contextWindow: 1000000
        maxOutput: 8192
        capabilities: ["large-context", "multi-modal", "fast", "coding"]
        costPer1k: { input: 0.075, output: 0.30 }
      - id: "gemini-3.8-pro"
        contextWindow: 2000000
        maxOutput: 8192
        capabilities: ["reasoning", "large-context", "complex-analysis"]
        costPer1k: { input: 1.25, output: 5.00 }

  - id: "anthropic-gateway"
    name: "Anthropic Gateway (FreeLLM)"
    type: "anthropic"
    auth:
      type: "custom"
      envVar: "ANTHROPIC_AUTH_TOKEN"
    baseUrl: "http://127.0.0.1:31415"
    models:
      - id: "auto"
        contextWindow: 200000
        capabilities: ["all"]
        costPer1k: { input: 0, output: 0 }
```

### 2. Orchestration Config (`orchestration.yaml`)

```yaml
orchestration:
  # Core agents always running
  coreAgents:
    - orchestrator
    - architect
    - coder-claude
    - coder-gemini
    - reviewer-security
    - reviewer-performance
    - test-engineer
    - documenter

  # Specialist agents (spawned on demand)
  specialistAgents:
    - frontend-specialist
    - backend-specialist
    - data-scientist
    - devops-specialist
    - mobile-specialist

  # Routing rules
  routing:
    # Task type → preferred providers/models
    "architecture": { primary: "openai/gpt-6-astra", fallback: "claude/claude-opus-5" }
    "security-review": { primary: "claude/claude-opus-5", fallback: "openai/gpt-6-astra" }
    "performance-review": { primary: "openai/gpt-6-astra", fallback: "claude/claude-opus-5" }
    "implementation": { primary: "claude/claude-sonnet-5", fallback: "gemini/gemini-3.8-flash-high" }
    "large-refactor": { primary: "gemini/gemini-3.8-flash-high", fallback: "claude/claude-sonnet-5" }
    "test-generation": { primary: "gemini/gemini-3.8-flash-high", fallback: "claude/claude-haiku-5" }
    "documentation": { primary: "claude/claude-haiku-5", fallback: "gemini/gemini-3.8-flash-high" }
    "frontend": { primary: "claude/claude-sonnet-5", fallback: "openai/gpt-5-turbo" }
    "backend": { primary: "openai/gpt-6-astra", fallback: "claude/claude-sonnet-5" }
    "data-ml": { primary: "gemini/gemini-3.8-pro", fallback: "claude/claude-opus-5" }

  # Conflict resolution
  conflictResolution:
    strategy: "consensus"  # or "orchestrator-decides", "weighted-vote"
    maxRounds: 3
    timeoutMs: 30000

  # Communication settings
  communication:
    logLevel: "verbose"  # "minimal" | "normal" | "verbose"
    retainHistory: 10000
    realtimeUpdates: true
    userVisible: true
    summaryIntervalMs: 5000  # How often to send summary to user

  # Cost controls
  costControl:
    maxCostPerTask: 5.00  # USD
    maxCostPerHour: 20.00
    preferCheaper: true
    trackUsage: true

  # MCP Integration
  mcp:
    enabled: true
    servers:
      - name: "filesystem"
        command: "npx"
        args: ["-y", "@modelcontextprotocol/server-filesystem", "/c/Users/Win11 Pro/Desktop/Athanor"]
      - name: "github"
        type: "http"
        url: "https://api.githubcopilot.com/mcp/"
        env:
          GITHUB_PERSONAL_ACCESS_TOKEN: "${GITHUB_TOKEN}"
      - name: "playwright"
        command: "npx"
        args: ["-y", "@playwright/mcp@latest"]
      - name: "firebase"
        command: "npx"
        args: ["-y", "firebase-tools@latest", "mcp"]
```

---

## Implementation Plan

### Phase 1: Foundation (Week 1)
1. Create provider abstraction layer
2. Implement agent registry and spawning
3. Build communication bus with event logging
4. Create configuration schema and validation

### Phase 2: Orchestration Engine (Week 2)
1. Implement task analysis and agent selection
2. Build delegation and result aggregation
3. Add conflict resolution mechanisms
4. Implement cost tracking and controls

### Phase 3: Communication Visibility (Week 3)
1. Build real-time communication dashboard UI
2. Implement message filtering and search
3. Add conversation threading view
4. Create agent activity timeline

### Phase 4: MCP Integration (Week 4)
1. Connect MCP servers to agents
2. Implement tool sharing across providers
3. Add MCP server health monitoring
4. Create MCP tool usage analytics

### Phase 5: Advanced Features (Week 5+)
1. Agent learning/memory persistence
2. Dynamic agent spawning based on workload
3. Cross-project agent sharing
4. Plugin system for custom agents

---

## User-Facing Features

### Communication Dashboard
- **Real-time message stream**: See every inter-agent message
- **Agent activity timeline**: Visual timeline of what each agent did
- **Conversation threads**: Click to expand full message context
- **Filter by**: Agent, task, message type, time range
- **Conflict visualization**: See disagreements and resolutions
- **Cost tracking**: Real-time cost per agent/provider

### Agent Management UI
- **Agent roster**: See all active agents, their provider/model, current task
- **Provider status**: Health, rate limits, latency per provider
- **Manual override**: Reassign tasks, spawn/kill agents
- **Configuration editor**: Visual config for routing rules, agent definitions

### Project Integration
- **IDE extension**: View communication in VS Code sidebar
- **CLI commands**: `orchestrator status`, `orchestrator logs`, `orchestrator delegate`
- **Hooks**: Auto-trigger on git commit, PR creation, test failure
- **Notifications**: Desktop/Slack/Discord for critical events

---

## Security Considerations

1. **API Key Management**: Encrypted storage, per-provider rotation
2. **Data Isolation**: Each agent only sees context it needs
3. **Audit Logging**: All inter-agent communication logged
4. **Rate Limit Protection**: Automatic backoff, provider failover
5. **Cost Alerts**: Configurable thresholds with notifications

---

## Example Workflow

```
User: "Build a user authentication system with JWT, refresh tokens, and 2FA"

Orchestrator (Claude Opus 5):
  → Analyzes task: backend, security, implementation, testing
  → Selects agents:
      - Architect (GPT-6-Astra): Design auth architecture
      - Coder-Claude (Claude Sonnet 5): Implement JWT + refresh
      - Coder-Gemini (Gemini Flash): Implement 2FA (large context for QR codes)
      - Reviewer-Security (Claude Opus 5): Security audit
      - Test-Engineer (Gemini Flash): Generate comprehensive tests
      - Documenter (Claude Haiku 5): Write API docs

Architect → Orchestrator: "Proposed architecture: [ADR draft]"
Coder-Claude → Orchestrator: "JWT implementation complete"
Coder-Gemini → Orchestrator: "2FA with TOTP + backup codes done"
Reviewer-Security → Coder-Claude: "Clarification: token rotation strategy?"
Coder-Claude → Reviewer-Security: "Using short-lived access (15min) + refresh (7d)"
Reviewer-Security → Orchestrator: "Security audit passed, minor suggestion on rate limiting"
Test-Engineer → Orchestrator: "Tests generated: 47 unit, 12 integration, 5 e2e"
Documenter → Orchestrator: "API docs written, ADR finalized"

Orchestrator → User: "Authentication system complete. All agents finished.
  Files created: 12 | Tests: 64 | Security: Passed | Cost: $0.47"
```

---

## Appendix: Disabled MCP Servers Cleanup

The following MCP servers in `claude_desktop_config.json` are disabled and can be removed or re-enabled:

```json
{
  "mcpServersDisabled": {
    "blender": { ... },           // Custom Blender socket - keep if using Blender
    "blender-2": { ... },         // mcp-for-blender - alternative
    "tradeora": { ... }           // TradeOra - keep if actively trading
  }
}
```

**Recommendation**: Move active MCP servers to `mcpServers` (enabled) and remove unused ones.
For the multi-provider system, configure MCP servers in `orchestration.yaml` instead.