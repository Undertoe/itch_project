# Parser Design

Temporary blueprint for the parser layer. Delete before merging.

`parse(span, handler)` processes every complete message in a span, then reports
where it stopped and why. It does no I/O and keeps no state between calls.

## Checklist

**Messages**
- [ ] `UnknownMessage`
- [ ] `DecodableMessage` concept
- [ ] `decode` / `encode` constrained to `DecodableMessage`
- [ ] `message_types` list, found by reflection
- [ ] Compile-time check that type letters are unique

**Handler contract**
- [ ] `HandlerReturn` concept
- [ ] `MessageHandler` concept
- [ ] Handler error type deduction

**Results**
- [ ] `ParseError`
- [ ] `ParseResult`

**Parsing**
- [ ] Framing
- [ ] Per-message step (check, decode, handle)
- [ ] Unknown-message step
- [ ] Dispatch table
- [ ] `parse`

**Cleanup**
- [ ] Remove `sub_span_read`, `ReadReturn`, `MessageLengths`
- [ ] Move `file_read_test` onto `parse`
- [ ] Delete this file

## Details

Design rule: every requirement on a caller's type is expressed as a concept.

### Messages

**`UnknownMessage`**
Stands in for any message whose type letter has no struct. Lives with the other
messages and uses `MessageType::INVALID` as its type, so it already satisfies
`ItchMessage`. Carries the letter that was received and the message length.

**`DecodableMessage`**
Narrower than `ItchMessage`. `ItchMessage` is anything a handler can receive;
`DecodableMessage` is anything that maps to bytes on the wire. `UnknownMessage`
is the first but not the second.

**`message_types`**
A compile-time list of every `ItchMessage` under the `messages` namespace,
including nested namespaces. Adding a message should only require writing its
struct. It sees only what is declared above it, so it belongs after all message
definitions.

**Unique letters**
Two structs sharing a type letter would silently replace one another in the
dispatch table. Make that a compile error.

### Handler contract

A handler is an object with `operator()(const Msg&)` overloads and whatever state
it needs. It never sees raw bytes. It may have a templated fall-through for
messages it doesn't care about.

**`HandlerReturn`**
An overload returns either `void` or `std::optional<E>`, where `E` is an enum of
errors. An empty optional means continue; any value means stop. Overloads in one
handler can differ. Non-fatal conditions belong in the handler's own state.

**`MessageHandler`**
The handler can be called with every type in `message_types`, and each call
returns a `HandlerReturn`. A message with no overload and no fall-through fails
here.

**Handler error type**
Worked out from the overloads, with nothing declared by the handler:

| Overloads return | Error type |
|---|---|
| Only `void` | None |
| One enum | That enum |
| Several enums | A `variant` of them, without duplicates |

`void` overloads never contribute to it.

### Results

**`ParseError`**
Problems with the byte stream itself. Only `BadLength` for now.

**`ParseResult`**

| Field | Holds |
|---|---|
| `remaining` | Where the caller continues from |
| `parse_error` | Optional; the stream is bad |
| `handler_error` | Optional; the handler stopped. Absent if it can't return errors |
| `failed_bytes` | Optional; the message behind either error, including its length prefix |

At most one error is ever set. Both spans are views into the caller's buffer.

| Outcome | `remaining` | `failed_bytes` |
|---|---|---|
| Finished | Empty | Not set |
| Needs more bytes (not an error) | Starts at the partial message | Not set |
| Parse error | Starts at the bad message, so the two overlap | The bad message |
| Handler error | Starts after the message, so the two are split | The handled message |

Calling `parse` again on `remaining` is safe after a handler error. After a parse
error it only hits the same problem again.

### Parsing

**Framing**
Each message is a 2-byte big-endian length followed by that many bytes, the first
being the type letter. Too few bytes for the prefix, or for the message it
promises, means more data is needed. A length of zero is `BadLength`.

**Per-message step**
One function per decodable type. Confirms the frame is the size that type should
be (`BadLength` if not), decodes it, calls the handler, and reports whether to
continue. The concrete message type should never leave this function.

**Unknown-message step**
Same role for unrecognized letters. There is no expected size to check, so it
hands the handler an `UnknownMessage`. The handler can stop the parse here too.

**Dispatch table**
Goes from a type letter to the right step. Built at compile time, one table per
handler type, with an entry for every possible byte value. Entries need a common
signature. Anything without a `DecodableMessage` goes to the unknown-message step.
Keep it isolated so it can be swapped for a switch and benchmarked later.

**`parse`**
Takes a span and a `MessageHandler` by reference, since the handler's state must
persist across calls. Loops over framing and dispatch until the bytes run out or
an error occurs, then fills in the result. The caller must keep leftover bytes
contiguous with whatever comes next.
