# 03 — MongoDB Compatibility Policy

## Target

MongoDB Server **4.2 and later**, through the latest stable server release available at release freeze.

The latest version is a moving target. At the start of each release cycle, resolve the current stable server version from official MongoDB release information and record the exact patch versions tested. Do not hard-code an assumed future version into policy.

## Version matrix

Maintain `test-matrix/mongodb-versions.yml` with:
- minimum supported major/minor: 4.2;
- every supported major/minor line after 4.2 that can be tested;
- latest stable release;
- exact patch version and image digest used in CI;
- EOL status;
- test status and date.

A version is not marked Supported until mandatory integration tests pass. If old releases cannot be tested in CI due to image/platform limitations, clearly mark them Best effort or Unsupported rather than claiming full support.

## Deployment topologies

Test separately:
- standalone;
- single-node replica set;
- multi-node replica set;
- sharded cluster (config servers, mongos, shards);
- Atlas-compatible connection path where credentials/network access permit.

At minimum, verify connection and basic operations on each topology. Advanced topology-specific features need their own tests.

## Connection and security matrix

Test combinations where applicable:
- standard URI and legacy connection fields;
- `mongodb://` and `mongodb+srv://`;
- direct connection and replica set discovery;
- IPv4 and IPv6;
- TLS with system trust, custom CA, invalid certificate, expired certificate, and client certificate;
- SCRAM-SHA-1 and SCRAM-SHA-256;
- X.509 authentication;
- SSH local port forwarding and supported key types;
- authentication database and URI-encoded credentials;
- connection timeouts, retry behavior, and server selection timeout.

Do not claim support for an authentication mechanism unless the selected driver and the application integration have been tested end-to-end.

## Feature compatibility

Build a capability table for:
- list databases/collections/views;
- find, insert, update, replace, delete;
- projections, sort, skip, limit, cursor paging;
- aggregation pipeline;
- indexes and index options;
- explain plans;
- users and roles;
- replica set status and configuration display;
- sharding metadata and balancer status where supported;
- transactions and sessions where exposed by UI;
- change streams if implemented;
- import/export;
- shell commands and shell helpers.

For each feature record:
- minimum server version;
- required topology;
- driver API/command used;
- expected UI behavior;
- test case ID;
- status and known limitations.

## Server-version detection

Use server-reported build information and capability checks. Avoid brittle parsing of version strings as the sole source of truth. Handle vendor-compatible services and managed services that may omit or alter fields.

## Unsupported/changed commands

MongoDB removes or changes commands over time. Use official server documentation and driver APIs. Do not blindly replay legacy commands. For each changed command:
1. identify old behavior;
2. identify current supported API;
3. implement a version/capability-aware adapter;
4. test both the minimum and latest supported server;
5. document degraded behavior if equivalent functionality is unavailable.

## Compatibility acceptance

- Every version labelled Supported has a CI test record.
- Minimum version 4.2 passes mandatory CRUD, BSON, authentication, TLS, and shell smoke tests where shell compatibility is claimed.
- Latest stable version passes the full mandatory suite.
- No silent data corruption or lossy BSON conversion.
- Unsupported feature combinations fail clearly and safely.
