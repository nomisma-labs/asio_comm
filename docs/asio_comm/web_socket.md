# WebSocket

This records the public [module interface][web-socket-module],
[parameters][ws-params-module], and
the [session implementation][web-socket-source]. The WebSocket timestamps received messages
with `nom::clock::now()` when the read completes. The diagram describes
bone `web_socket::session`. The wrapper constructs its first session eagerly; the first
`connect()` starts that session, and later attempts close and replace the previous session. Usage examples are in the [WebSocket example README][web-socket-example].
Usage constraints, deferred work and validation coverage follow the event descriptions.
See [WebSocket Ping and heartbeats][websocket-ping] for control-Ping design, probe state
transitions and exchange-specific application heartbeat policies.
The diagram assumes the existing contract of serialized calls and nonthrowing delegates.
`web_socket` holds the session and forwards commands and queries. Its `connect()` only checks
whether the session is still in its initial `init` state; otherwise it closes and replaces it.
It does not dispatch session states or depend on specific post-close states. The state machine
and its transition rules belong to `session`.

A client can offer RFC 7692 compression by setting `ws_params::permessage_deflate` before
connecting. Beast negotiates the extension at upgrade and delivers decompressed application
messages subject to `max_message_size`. Compression is disabled by default.

## State diagram

Top-level state captions show `status_`. The `connecting` group expands its sequential operation
stages; these are not additional `ws_status` values. A fresh session starts in `init`;
`session.connect()` enters `connecting` before starting resolution. Terminal sessions are never reused.
Ownership and destruction are described below; callback guards use `status_` only.
Each stateful session operation or handler uses one `switch`/`case` for entry-state dispatch.
Mid-function state checks, such as guards after delegate calls, use concise
`if (status_ ...)` conditions. A switch on control-frame kind handles a separate input.
Edge labels use **event [condition] / action**; entering a top-level state implies its stored status.
Multiple events on one transition are separated by commas; `/` separates an event from its actions.
Transitions from the `connecting` group apply to every stage within it.
All `close()` edges share the cleanup actions described below the diagram.

```mermaid
stateDiagram-v2
    direction TB

    [*] --> Init
    state "init" as Init
    Init --> Init: close() / no-op
    Init --> Connecting: **[connect]** / arm connection deadline, async_resolve

    state "disconnected" as Disconnected
    state "connecting" as Connecting {
        direction TB
        state "resolving" as Resolving
        state "tcp_connecting" as TcpConnecting
        state "ssl_handshaking" as SslHandshaking
        state "ws_handshaking" as WsHandshaking

        [*] --> Resolving
        Resolving --> TcpConnecting: ResolveDone / TCP connect
        TcpConnecting --> SslHandshaking: TcpConnectDone / TLS handshake
        SslHandshaking --> WsHandshaking: TlsHandshakeDone / WS handshake
    }
    state "connected" as Connected
    state "disconnecting" as Disconnecting
    state "conn_failed" as ConnFailed

    WsHandshaking --> Connected: WsHandshakeDone<br/>/ cancel connection deadline, on_connected, start I/O if still connected
    Connecting --> ConnFailed: ConnectError, ConnectSetupException<br/>/ close transport, emit network_error
    Connecting --> ConnFailed: ConnectionDeadline<br/>/ close transport, emit network_error
    Resolving --> ConnFailed: ConnectStartException / close transport, rethrow

    Connected --> Connected: ReadDone [ok]<br/>/ ws_data, next read unless disconnected
    Connected --> Disconnecting: shutdown [write failure]<br/>/ cancel timers, async_close
    Connected --> Disconnected: Ping deadline missed or active probe fails<br/>/ close transport, on_disconnected with diagnostic reason
    Connected --> Disconnected: ControlFrame [close], ReadDone [error]<br/>/ cancel enabled timers, on_disconnected

    Disconnecting --> Disconnecting: ReadDone [ok] / ws_data, next read unless disconnected
    Disconnecting --> Disconnected: ControlFrame [close], ReadDone [error],<br/>CloseDone [any] / on_disconnected
    Disconnected --> Disconnected: Pending completion<br/>/ no delegate calls or new I/O

    Connecting --> ConnFailed: close()
    Connected --> Disconnected: close()
    Disconnecting --> Disconnected: close()
    ConnFailed --> ConnFailed: close(), pending completion<br/>/ no delegate calls or new I/O

    classDef pendingStyle fill:#ADD8E6
    classDef terminalStyle fill:#A9A9A9
    classDef liveStyle fill:#9ACD32
    classDef disconnectingStyle fill:#FFD580

    class Resolving,TcpConnecting,SslHandshaking,WsHandshaking pendingStyle
    class Disconnected,ConnFailed terminalStyle
    class Connected liveStyle
    class Disconnecting disconnectingStyle
```

- `disconnecting` reports that an internal graceful close has started. `is_connected()` is
  false and `send()` returns false. Successful timer callbacks stop,
  and callers prevent further `shutdown()` requests. Pending reads can still deliver data.
- The wrapper always holds a session and reports that session's status and identity. Before
  its first attempt it reports `init`. Closing an unused client is a no-op and retains its
  identity; the first `connect()` starts that session. Reconnect closes the old session and
  constructs a fresh `init` session with a new identity before starting it.
- `close()`, called by **[close]**, replacement **[connect]**, or **[destroy]**, is a no-op in
  `init`. Otherwise it maps `connecting` to `conn_failed` and `connected`/`disconnecting` to
  `disconnected`, and preserves an existing
  terminal status. Selecting `conn_failed` releases setup storage and cancels pending resolution
  and the connection deadline.
  It then independently disables Beast handshake/close timeouts and attempts TCP close and
  timer cancellation.
  Cleanup exceptions are suppressed; no event is delivered. The wrapper retains its session
  and identity after close, until reconnect or destruction.
- `parent_` retains the holder's address in every state. The wrapper may still own a terminal
  session for status and identity queries. Reaching a terminal state does not destroy the
  object: pending handlers may retain shared ownership. Their entry-state switches suppress
  further work and notifications in terminal states, without dereferencing the parent.
  After owner destruction the retained address must not be used. Destruction of the session
  occurs when the last shared owner releases it.
- `conn_failed` is terminal for the same session. Setup failure or cancellation before connection
  selects it; further connection completions do nothing, `send()` rejects writes, and repeated
  `close()` preserves it. Reconnect replaces the session rather than resetting that terminal state.
  Complete transport cleanup remains a separate concern.
- The resolver, connection-deadline timer and HTTP Host-header string belong to a uniquely owned setup object. It is
  allocated inside `connect()` after entering `connecting` and released when status becomes
  `connected` or `conn_failed`, before notification. Terminal completion guards run before accessing setup storage, so
  canceled operations can finish after it is released. An unused `init` session has no setup
  allocation; reconnect starts with fresh setup storage. Destroying the setup timer cancels
  its wait, including an expired completion that has not yet been dispatched.
- `shutdown()` is an internal helper that requires connected status. Any other status is
  a precondition violation: assert, or log and return when assertions are disabled. Pending attempts are
  cancelled through `close()`. Every transition to `conn_failed` or `disconnected` uses
  `set_status<NewStatus>()`, which updates status before notification or further error construction.
  Debug checks require transitions to advance in enum order; selecting `init` after construction
  is rejected at compile time. The parent link does not encode session status.
- The first close-frame, read-error or close-completion handler that sees `connected` or
  `disconnecting` sets `disconnected` and emits `on_disconnected`. Later handlers do not emit another terminal event.
  A `CloseDone` error does not select `ConnFailed` on this path.
- Self-loops mean no change to `status_`. Other unchanged-state cases are listed below.
  Read, control-frame, ping and close completions stop when disconnected.
  Delegate calls are synchronous; `close()` or reconnect in a
  callback sets the old session to disconnected. Read handlers recheck for disconnection,
  and handshake handlers require connected status before starting I/O.

## Events

Names such as `ResolveDone` label outcomes handled by existing callbacks, not new C++ event types.
The four connection-chain `Done` events denote success; failures are represented by `ConnectError`.
Other completion events can carry either result: `ok` means a clear error code, and `error`
means a nonzero error code. Completion handlers can arrive after cancellation, including
with success if already queued.

### Client commands and lifetime

- **Move construction** transfers the session with its delegate, parameters, endpoint, and backend state
  to the destination and updates the session's owner. The source receives a fresh `init`
  session for the same endpoint, with default parameters and no delegate. Both wrappers retain
  valid, always-present sessions. Preparing the replacement can allocate and throw; the source
  remains unchanged if that preparation fails. Move construction is therefore not `noexcept`.
- **Move assignment** is `noexcept`: exchange the two wrappers' state and swap the sessions'
  parent pointers, then call `other.close()` on the former destination session. Swapping is
  independent of session status. The source receives the destination's former state after close;
  it remains usable, including for a new `connect(delegate)`. Old destination completions retain
  their terminal session and cannot notify either wrapper. Self-move is a no-op. Terminal
  sessions retain their status and acquire their new holder's address. TLS contexts keep their heap addresses.
- **Copying** remains disabled: duplicating ownership of an active connection has no defined
  meaning. The delegate travels with its session during moves; user captures retain their values.
- **`[connect]`** — `web_socket::connect(delegate)`: use the eagerly created session directly
  while it is still in `init`; otherwise close and replace it with a fresh session. Set the
  session's delegate and forward `connect()` to the selected session. A replacement copies
  the delegate before the old session is released, including for `connect(client.delegate())`.
  The wrapper does not inspect the old session's state after close. Read the owner's `ws_params`
  through `parent_`; parameters, including headers, persist across reconnects and are not copied
  into the session.
  The session's `connect()` dispatches through `switch (status_)`: `init` enters `connecting`,
  constructs the enabled timers, allocates setup storage, arms the connection deadline, and starts DNS resolution; other
  states log an error and do nothing. Terminal sessions are never reused. If timer construction,
  setup allocation or DNS initiation throws, the session
  becomes `conn_failed` and closes the transport before the original exception propagates to the caller;
  no delegate event is emitted. If replacing the delegate
  or allocating the next session throws, the existing session remains installed with its
  current status. Construction of the wrapper itself now includes allocation and construction
  of the first session and TLS/WebSocket stream. Optional timer objects are constructed by `connect()`.
- **`[close]`** — `web_socket::close() noexcept`: no-op in `init`; otherwise select
  or preserve the appropriate terminal state, then independently disable Beast handshake/close
  timeouts and attempt TCP close and cancellation of each application timer. Setup destruction
  cancels resolution while aborting a connection attempt. Cleanup exceptions are suppressed without
  logging or delegate calls; a failed cancellation may leave an operation pending until it
  completes naturally. Its completion cannot notify the delegate. There is no final event or
  buffered-data flush. Repeated close preserves both the terminal status and session identity.
- **`[destroy]`** — owner destruction calls `close()` and releases its shared ownership.
  Pending handlers keep the terminal session, its delegate, and the delegate's captures alive
  until their completion or destruction.
  They check status before accessing the retained parent address.
  `shared_ptr` is required by this lifetime scheme: substituting `unique_ptr` and raw captures
  would destroy the session while queued handlers still reference its transport or buffers.
  Unique ownership would require a separate operation-state lifetime or an explicit drain
  contract before reconnect/destruction; neither is provided by this API.
- **`[send]`** — blocking write returning a `[[nodiscard]]` bool. A complete write returns true;
  short writes and error-code failures request `shutdown()` and return false. The wrapper
  delegates directly to its always-present session: connected writes; every other state logs
  a warning and returns false without writing.
- **`[update_delegate]`** — replace the current session's delegate; no lifecycle transition.
  `delegate()` borrows that session's `ws_delegate`. A borrowed reference remains valid while
  its session lives; reconnect installs a different session with its own callback storage.
- **Parameter updates** — `params()` returns `const ws_params&`. `update_params(const ws_params&)`
  replaces the whole configuration only in `init`, `conn_failed`, or `disconnected`. It first
  calls `ws_params::validate()` and throws `std::invalid_argument` with the same diagnostic for
  invalid values. A valid update during `connecting`, `connected`, or `disconnecting` throws
  `std::logic_error`. Validation precedes the state check. The wrapper owns all update logic;
  the session continues reading its parent's settings, which remain fixed throughout an attempt.
  Validation, state rejection, and copy/allocation failure leave settings, status, session identity,
  and pending operations unchanged. Copying a candidate and swapping it into place provides the
  commit guarantee, including `update_params(client.params())`. Calls must remain serialized.
  Accepted settings persist across reconnects; `update_params({})` restores defaults while inactive.

`ws_params::validate() const` returns `std::expected<void, std::string>`. It is independent of
session state and performs no I/O or mutation. Success is an empty expected value; failure is
the first field diagnostic, such as `/active_ping/pong_timeout_sec must be positive` or
`/headers/1/name duplicates an earlier header`. Error-string allocation can still throw.

| Parameter | Validation |
| --- | --- |
| `async_operation_timeout_sec` | Positive. One DNS-through-WebSocket-upgrade connection budget and, independently, a deadline for each active Ping write. |
| `passive_ping` | Optional `server_ping_watchdog`; `ping_timeout_sec` must be positive. Defaults to absent. Enforces a server control Ping deadline from handshake completion and after each received Ping. |
| `active_ping` | Optional `client_ping_probe`; `ping_period_sec` and `pong_timeout_sec` must be positive. Defaults to absent. Presence enables one control probe at a time, with a Pong deadline from successful write completion. Every control Pong is an event: it starts the next interval in `send_done`, or fails the probe in `waiting_to_ping` / `sending_ping`, regardless of payload. |
| Socket buffer sizes | Between 1 and `INT_MAX`; OS acceptance is determined when socket options are applied. |
| `max_message_size` | Incoming-message byte limit in `[1, UINT_MAX]`; defaults to 16 MiB. Applies to the entire message across fragments, independently of socket buffers. |
| `agent_name` | Contains non-whitespace content, valid HTTP field-value characters, and a supported field length. |
| Header names | Nonempty HTTP tokens, within the backend limit, unique under case-insensitive comparison. |
| Header values | Empty values are allowed; reject CR, LF, NUL, other controls except HTAB, and DEL. Values must fit the backend limit. |

The current backend supports at most 65,533 bytes for a field name or value, including
`agent_name`. `Host`, `Connection`, `Upgrade`, `Sec-WebSocket-Key`, `Sec-WebSocket-Version`,
`Sec-WebSocket-Accept`, `Sec-WebSocket-Extensions`, `Content-Length`, and `Transfer-Encoding`
are managed handshake/framing fields and cannot be overridden. `User-Agent` remains an allowed
override of `agent_name`; `Sec-WebSocket-Protocol` is not reserved by this validator.
Header syntax follows the [HTTP field rules][http-field-rules].

`max_message_size` is applied before the WebSocket handshake on each attempt. A message whose
declared or accumulated length exceeds it fails the read without delivering a partial
`ws_data` event; the peer receives WebSocket close code 1009. The application receives
`on_disconnected` with `Incoming WebSocket message exceeds max_message_size=N bytes` in
`reason`. The TLS adapter preserves Beast's WebSocket result and retains any TLS teardown
error separately; it is appended as `; TLS shutdown error: ...` instead of replacing the
protocol diagnostic. Close-write failures can still be reported as transport errors before
teardown begins. Zero is rejected rather than
requesting the backend's unlimited mode. This setting does not limit outgoing messages or total
process memory, and the receive buffer can retain allocated capacity after consuming a message.
See [Beast's message-size option][beast-message-size-option]
and the [Spot symbol provider][binance-spot-provider].

### Connection completions

These handlers dispatch through `switch (status_)`: connecting handles the current stage,
`conn_failed` ignores its completion, and all other states assert, or log and return when
assertions are disabled. `connect()` sets connecting before starting DNS resolution; each
successful stage starts the next operation without changing that status. Connection stages
run sequentially, with only one stage pending at a time. A connection error sets `conn_failed`,
closes the transport and ends the chain before notifying the application. Cancellation through
`close()`, reconnect, or owner destruction also sets
`conn_failed` before cancelling setup operations, so queued completions stop without checking
`parent_`. This includes successful completions already queued when cancellation occurs.
The synchronous socket setup and handshake request decorator assert connecting.
Setup and operation-initiation exceptions inside these completion handlers select `conn_failed`
and close the transport in the catch body. A local notification lambda invokes the session's delegate
and emits `network_error` directly from the catch. The event identifies the failed stage and carries
`std::exception::what()`, or `Unknown exception` for other exception types. The original setup
exception is suppressed. Message copying and notification happen after the status change; exceptions
from a catch body propagate instead of being caught by another handler of the same try block.
Ordinary completion errors use the same notification lambda. The wrapper continues owning the
terminal session until reconnect or destruction; its socket is already closed and its waits canceled.

- **`ResolveDone`** — `on_resolve`: successful DNS resolution starts TCP connect.
- **`TcpConnectDone`** — `on_connect`: successful TCP connection and SNI setup start the
  TLS handshake.
- **`TlsHandshakeDone`** — `on_ssl_handshake`: successful TLS handshake starts the
  WebSocket handshake with the owner's current `params().headers` and `agent_name`.
- **`WsHandshakeDone`** — `on_handshake`: successful WebSocket handshake captures its completion time, sets
  `connected` and emits `on_connected`. If still connected after the delegate returns, start
  the read/control callbacks and the independently optional active/passive Ping timers. Calling `close()` or
  triggering a write-failure shutdown from the delegate prevents this work from starting.
- **`ConnectError`** — diagram shorthand for an error in any of those four completions, or SNI
  setup failure inside `on_connect`. Close the transport and emit `network_error`.
- **`ConnectionDeadline`** — `on_connection_deadline`: while `connecting`, abort the transport,
  enter `conn_failed` and emit one `network_error` with description `Connection timeout` and
  message `Connection deadline exceeded after N seconds`. The same deadline covers all four
  stages; completing a stage does not restart it. Pending setup completions are then ignored.
- **`ConnectStartException`** — timer construction, setup allocation or DNS initiation throws
  during the caller's `connect()` invocation.
  Set `conn_failed`, close the transport and rethrow to that caller; no delegate event.
- **`ConnectSetupException`** — setup or operation initiation throws inside `on_resolve`,
  `on_connect`, `on_ssl_handshake`, or the connecting-phase setup in `on_handshake`.
  Set `conn_failed`, close the transport, notify through `network_error`, and finish the handler without
  rethrowing the reported exception. Operations started after entering connected
  use the existing behavior and need a separate exception-cleanup policy.

### Read, control-frame and close completions

- **`ReadDone(ec, bytes_transferred)`** — `on_receive`: complete message or read error.
  Dispatch through `switch (status_)`: connected and disconnecting share the read handler;
  disconnected completions are ignored. Other states assert, or log and return when assertions
  are disabled. Success timestamps and emits `ws_data`, consumes the buffer and
  rearms unless disconnected during the delegate call. Error cancels enabled timers, sets
  disconnected and emits `on_disconnected`; remaining buffered bytes are not delivered.
- **`ControlFrame(kind)`** — `on_control`: `ping`, `pong` or `close`, dispatched through
  `switch (status_)`. Connected and disconnecting share frame handling: the handshake started
  reading, and pending operations may still process control frames after `shutdown()` starts.
  Ping refreshes the enabled passive deadline; Pong is dispatched to enabled active probing.
  Close cancels
  enabled timers, sets `disconnected` and emits `on_disconnected` (`Closed by server`).
  Disconnected callbacks are ignored after `close()`, a prior peer close, a read error, or
  `on_shutdown()`. Other states assert, or log and return when assertions are disabled.
- **`CloseDone(ec)`** — `on_shutdown`: local WebSocket close result, successful or not.
  Dispatch through `switch (status_)`. The disconnecting case sets `disconnected` and
  emits `on_disconnected` with an empty or error reason. The disconnected case does nothing;
  all other states assert, or log and return when assertions are disabled.

Valid `ReadDone` entry states and their origins:

- `connected`: `on_handshake()` set connected and started the first read; subsequent successful
  reads rearm the loop while no close has started.
- `disconnecting`: `shutdown()` set disconnecting after a write failure,
  before a pending read completion was delivered. A `ws_data` delegate can also cause a write
  failure; after it returns, the read handler rearms while disconnecting. Completed messages
  are still delivered in this state.
- `disconnected`: `close()` (including reconnect/destruction), the peer-close control callback,
  or `on_shutdown()` changed the state before the pending read completion was delivered.
  Ignoring it avoids callbacks after close or owner destruction and duplicate terminal events.

`ReadDone` cannot occur while init, connecting or conn_failed: reads start only after a successful
handshake, and a session is never reused. A previous read error does not produce another read
completion: only one read is outstanding, and its error path does not rearm. The switch's
default branch expresses the entry-state invariant.
`CloseDone` cannot arrive while init, connected, connecting or conn_failed: `shutdown()` sets
disconnecting before starting the operation. The switch's default branch rejects these
states and unknown status values.

### Timers and internal close request

See the separate [active Ping state machine][active-ping]
for probe statuses and callback ordering.

Active Ping probing and the passive Ping deadline have independent optional `nom::timer` instances.
`connect()` constructs each only
when its policy is enabled; the waits start after a successful handshake. Cancellation
checks whether the timer exists. Parameters can still be changed before the first connect.
Canceled and superseded completions are suppressed before reaching the session.
An unexpected Boost timer error terminates the application with a fatal error message.

- **Passive Ping deadline.** When `passive_ping` is present, the first server control Ping is
  required within `ping_timeout_sec` of handshake completion. Each server Ping starts another
  full interval; data, application heartbeats, and Pongs do not refresh it. Expiry closes the
  transport immediately, enters `disconnected`, and emits one `on_disconnected` with reason
  `Passive Ping timeout: no server Ping within N seconds`. It does not wait for a close reply.
  Explicit close, peer close, read failure, and graceful shutdown cancel this deadline.
- **Active Ping/Pong probe.** When `active_ping` is present, wait `ping_period_sec` after
  handshake and after each completed probe. Send one control Ping with a fresh payload and
  bound its write completion by `async_operation_timeout_sec`, including time queued behind
  another control write. Successful completion replaces that deadline with `pong_timeout_sec`.
  Every control Pong is dispatched regardless of payload: in `send_done`
  it starts the next interval; in `waiting_to_ping` or `sending_ping` it fails the probe.
  Thus an unsolicited or duplicate Pong during the interval disconnects. Server Pings and
  data cannot satisfy the probe. Pong and timeout events are handled in dispatch order.
  A Pong timeout closes the transport immediately and emits one `on_disconnected` with reason
  `Active Pong timeout: no Pong within N seconds`. A send timeout likewise disconnects with
  `Active Ping send timeout: write did not complete within N seconds`. Ping write errors
  also disconnect with a diagnostic reason. Every close/error path cancels probing;
  canceled or superseded waits and late completions cannot rearm a terminal session.
- **`shutdown()`** — internal close request after a handled write failure. Requires
  connected status, then sets `disconnecting`, cancels enabled timers and starts `async_close(normal)`.
  Closing uses the existing WebSocket timeout settings; no TCP deadline is enabled here.
  Any other status is a precondition violation. All callers enforce the connected-state requirement.

Control-Ping timer callbacks act only while connected; session state guards also suppress late Ping-write
completions after shutdown or `close()`. `shutdown()` has no public API and does not cancel
connection attempts.

The connection deadline uses `params().async_operation_timeout_sec`, starting before DNS
resolution and ending on WebSocket handshake success, failure or cancellation. It uses
[`nom::timer`][timer], with a weak session capture. Socket buffer sizes are applied after
TCP connects. Beast's TCP and opening-handshake deadlines are disabled; its client close
timeout is enabled after the successful upgrade. Idle timeout and automatic Pings remain disabled.
Each active Ping write independently reuses `async_operation_timeout_sec` through its probe timer.

### Emitted delegate events

These are outputs of the current machine, shown as actions on edges:

- **`nom::event::on_connected`** — successful WebSocket handshake, after status becomes `connected`.
- **`nom::event::ws_data`** — successful read; borrows the message until the callback returns.
- **`nom::event::on_disconnected`** — the first applicable peer-close, read-error or close-completion
  handler that changes status from `connected` or `disconnecting` to `disconnected`.
- **`nom::event::network_error`** — connection-chain failure. A read or close-completion error while
  connected or disconnecting emits `on_disconnected` instead. The handler that selects a
  terminal state invokes its delegate with `*parent_` as the event owner. Later completions in that state
  do nothing and never access the parent.

## Usage constraints and deferred work

- **Calls and callbacks.** Serialize client calls, parameter updates and completions. Delegates
  must not throw or replace the delegate while it is executing.
  Serialize moves with both wrappers' calls and completions, and perform them outside delegate
  invocation; post a move if requested by a callback. Captured references to the original wrapper
  still refer to it after moving: use the event's `web_socket&` argument to operate on its owner.
- **Blocking writes.** `send()` blocks the executor, so a timer on that executor cannot interrupt
  it. Queued sends and backpressure are outside the current API. Interaction with pending ping
  or automatic control-frame writes still needs review: serialized handlers alone do not
  prevent asynchronous operations from overlapping. The receive-callback resubscription cases
  passed; [WS-03][ws-03] is closed as unconfirmed. Conditional
  buffering and a send gate are deferred pending a reproducible failure or an explicit API requirement.
- **Liveness and data freshness.** Active/passive control-Ping policies monitor connection
  availability. Data-freshness monitoring belongs to the subscriber, which can distinguish
  market updates from application heartbeats, acknowledgements and other messages. Use a
  [subscriber-owned timer][timer], refresh it only for relevant data, and choose the timeout
  and close/reconnect policy there. The WebSocket client does not close merely because data is
  quiet; Beast's idle timeout and automatic idle Pings remain disabled.
  Live Ping/network-loss validation remains pending in [WS-06][ws-06].
  Active/passive deadlines use generation-based cancellation through `nom::timer`.
  The connection attempt has a separate DNS-through-upgrade deadline, including when both Ping policies are disabled.
- **Exceptions after connection — deferred.** Read/ping/timer initiation, control-callback
  installation and graceful-close initiation can throw with other operations pending and the
  session still connected or disconnecting. These paths have no automatic notification/cleanup
  policy; `close() noexcept` remains available to the caller. Error reporting itself allocates
  and can also fail.
- **Event scope.** Received text/binary type and structured peer close code/reason are not exposed.

## Validation

The existing tests cover:

- URL/enum integration, eager initial session, retained identity/status after close, replacement,
  and close/destruction with queued completions either drained or discarded by context destruction.
- Injected allocation failures during connection initiation, plus an allocation guard while
  closing pending setup and suppressing its queued completion.
- Connection-deadline expiry during delayed DNS (Linux test-executable resolver interposition),
  blocked TCP connect (Linux loopback accept backlog), TLS and WebSocket upgrade. A combined-stage
  delay verifies one overall budget. Success, rejected upgrade, close/destruction, late cancellation,
  move construction/assignment and reconnect check timer lifetime and single-error delivery.
- Local TLS send/echo, fragmented messages with interleaved ping/pong, server-pushed data,
  peer close, partial-frame EOF, close from a data callback, and certificate/hostname rejection.
- Validated headers/User-Agent settings, retained/reset parameters on reconnect, three successive
  configured pings, rejected active updates, rejected upgrades, retained terminal
  state after rejected sends/close, and recovery through a fresh connection.
- Write-failure transition to disconnecting, rejected further sends, one terminal notification,
  and prevention of receive/timer startup when closing from the connected callback.
- Separate consumers built against both the source tree and installed package.
- Move construction/assignment before connection and during setup, transfers with pending
  reads/heartbeats after connection, cancellation of a destination attempt, terminal sessions,
  usable moved-from wrappers, self-move, and replacement-allocation failure.
- Callback replacement during setup, reconnecting from the current session's borrowed
  callbacks, and callback-capture lifetime while canceled operations are drained or discarded.
- Parameter boundaries, HTTP syntax/lengths, duplicate and reserved headers, all six update
  states, and unchanged configuration after validation, state, or injected copy failures.
- Byte-exact large sends and receives around 64 KiB and above 2 MiB, snapshots above 17 MiB,
  fragmented input with interleaved control frames, and configured/default message-limit rejection.
- Message-size diagnostics with the configured byte limit across clean TLS teardown, a close
  reply during teardown, and abrupt transport loss; unrelated protocol errors retain their cause.
- One-shot Spot symbol retrieval through the relay, complete raw output, basic API error checks,
  partial-response rejection, and command-line validation against local TLS peers.

- Passive Ping deadlines: first-Ping timeout, repeated refresh and subsequent silence, data/Pong
  independence, disabled monitoring with automatic Pongs, slow connected handlers, delayed
  handshake, terminal cleanup, move, and reconnect from the timeout callback.

- Active probes: arbitrary/empty/old payloads accepted in `send_done`, unsolicited/duplicate
  Pongs rejected in `waiting_to_ping`, slow replies, silence, unrelated data and server Pings,
  delayed callback delivery and event ordering, blocked Ping sends and recovery, disabled probing,
  terminal cancellation during interval and response waits, move, and reconnect.

Live Ping/network-loss validation and the deferred write/exception cases above remain pending.
Subscriber data classification and freshness monitoring are application responsibilities.

[web-socket-module]: ../../src/asio_comm/web_socket.cppm
[ws-params-module]: ../../src/asio_comm/ws_params.cppm
[web-socket-source]: ../../src/asio_comm/web_socket.cpp
[web-socket-example]: ../../apps/web_socket_example/README.md
[websocket-ping]: web_socket_ping.md
[http-field-rules]: https://www.rfc-editor.org/rfc/rfc9110.html#section-5
[beast-message-size-option]: https://www.boost.org/doc/libs/latest/libs/beast/doc/html/beast/ref/boost__beast__websocket__stream/read_message_max/overload1.html
[binance-spot-provider]: ../../apps/binance/binance_spot_symbol_provider/README.md
[active-ping]: web_socket_ping.md#active-ping-state-machine
[timer]: timer.md
[ws-03]: ../../src/asio_comm/ws_current_work.md#ws-03
[ws-06]: ../../src/asio_comm/ws_current_work.md#ws-06
