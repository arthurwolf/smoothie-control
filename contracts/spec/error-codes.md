# Stable errors 0.1

All errors are `{code,message,retryable,path?,source_line?,source_column?,details?}`. Details are bounded non-secret JSON. Unexpected adapter exceptions become adapter_error. Expected validation is returned, never thrown.

| Code | Condition | State policy |
|---|---|---|
| invalid_config | Invalid host limits, viewport, measurement port or theme | No service created |
| invalid_utf8 / yaml_syntax / duplicate_key | Invalid encoding/subset/sibling key | No decoded document |
| limit_exceeded | Byte/depth/queue/geometry/action limit | Reject before commit |
| unsupported_schema_version | Version other than exact string 0.1 | Preserve visible screen |
| invalid_content / unknown_field | Type, shape, field or reference invalid | No candidate activation |
| invalid_path / path_collision | Non-root-confined or colliding name | Reject package |
| invalid_binding / unknown_value / arithmetic_error | Expression or value invalid | Unknown render value; never implicit zero |
| at_root / navigation_busy | Back without predecessor / candidate already loading | No navigation change |
| request_exhausted / stale_completion | Key space exhausted / retired or unknown owner | No result applied |
| invalid_input | Numeric draft grammar, range or step invalid | Preserve draft and expose rejection |
| adapter_error | Read-only host boundary failed | Reject local change; fail a matching candidate without losing visible owner |
| invalid_dialog_result / permission_denied | Invalid modal outcome / foreign scope write | No mutation |
| integrity_mismatch / missing_file / unsupported_capability | Candidate inventory invalid | Retain active revision |
| canceled / timeout / shutdown / disposed | Lifetime termination | Retire local ownership, no machine reversal claim |
| invalid_time / reentrant_dispatch | Clock regression / recursive entry | Reject dispatch |
| measurement_failed / invalid_theme | Recoverable rendering input | Defined fallback and diagnostic |
| publication_failed / recovery_unverified | Durable selection not proven | Retain previous revision |

Retryable defaults false; hosts may explicitly classify transient transport failures. Error code strings are open to compatible service-specific additions by their owners, with documented policy.
