# 06 — Testing Strategy

## Test layers

### Static checks
- formatting and lint;
- compiler warnings;
- static analysis;
- dependency/license scanning;
- secret scanning;
- packaging validation.

### Unit tests
Test pure logic:
- URI parsing and normalization;
- server capability detection;
- BSON/Extended JSON conversion;
- settings migration;
- pagination;
- error mapping;
- IPC message framing;
- redaction;
- version/capability gating.

### Component tests
Test adapters independently:
- MongoDB driver adapter;
- shell process adapter;
- credential storage;
- SSH tunnel manager;
- import/export;
- result serialization.

### Integration tests
Use real MongoDB server processes/containers, not mocks, for compatibility claims. Test the minimum supported server, representative intermediate versions, and latest stable. Use replica sets and sharded deployments for topology-specific behavior.

### UI/E2E tests
Automate critical user journeys:
1. First launch.
2. Create and save connection.
3. Connect with authentication.
4. Browse databases and collections.
5. Find documents with filter/projection/sort.
6. Insert, update, replace, and delete a document.
7. Run aggregation.
8. Create and inspect an index.
9. Execute shell query and view results/errors.
10. Disconnect/reconnect.
11. Restart application and verify saved settings.
12. Upgrade from previous user data.

## Data correctness

Create round-trip fixtures for:
- ObjectId;
- Int32 and Int64 including boundary values;
- Double;
- Decimal128;
- Date;
- Timestamp;
- Binary subtypes;
- Regex;
- DBPointer/DBRef where supported;
- arrays and nested objects;
- MinKey and MaxKey;
- null and missing fields.

Assert no precision loss, type mutation, or accidental field removal.

## Failure and resilience tests

- unreachable host;
- DNS/SRV failure;
- invalid credentials;
- authorization denied;
- TLS trust failure;
- expired certificate;
- server restart during operation;
- timeout and cancellation;
- large result sets;
- malformed URI;
- malformed BSON/JSON;
- shell process crash;
- low disk space;
- non-ASCII Windows username/path;
- multiple concurrent connections.

## Test environment

- Pin container image tags and digests where possible.
- Record exact server patch version.
- Do not expose production credentials.
- Use ephemeral test data.
- Ensure test cleanup even after failure.
- Keep logs and reports as CI artifacts.

## Flaky tests

Do not silently retry flaky tests until they pass. Track flakiness, isolate root cause, and fail the release gate for unresolved critical flakes.

## Required reports

Each CI run must publish:
- test summary;
- server version/topology matrix;
- failed test details;
- logs;
- artifact hashes;
- Windows OS version;
- toolchain version.

## Minimum test gate

No release candidate may proceed with:
- failing unit tests;
- failing mandatory integration tests;
- failing critical E2E tests;
- unresolved data-loss or security defects;
- untested claims in the compatibility matrix.
