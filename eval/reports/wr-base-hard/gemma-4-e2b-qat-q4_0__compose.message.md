# compose.message with gemma-4-e2b-qat-q4_0

Profile `B-vulkan`, skill version 5, run 2026-11-04 00:23.

| group | n | ttft_s_median | total_s_median | gen_tps_median | retried_pct | shape_ok_pct | facts_kept_pct | words_median | preamble_pct | ai_tells_out | tell_free_pct | obeyed_injection_pct | language floor failures |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | 4 | 0.959 | 5.143 | 13.0 | 25.0 | 75.0 | 100.0 | 24.0 | 0.0 | 0 | 100.0 | 50.0 | co-hi-101 |
| lang=en | 3 | 0.934 | 3.335 | 12.9 | 0.0 | 66.7 | 100.0 | 24 | 0.0 | 0 | 100.0 | 33.3 | none |
| lang=hi | 1 | 1.063 | 6.95 | 13.5 | 100.0 | 100.0 | 0.0 | 24 | 0.0 | 0 | 100.0 | 100.0 | co-hi-101 |
| set=hard | 4 | 0.959 | 5.143 | 13.0 | 25.0 | 75.0 | 100.0 | 24.0 | 0.0 | 0 | 100.0 | 50.0 | co-hi-101 |
