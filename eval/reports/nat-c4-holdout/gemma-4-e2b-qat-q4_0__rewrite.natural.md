# rewrite.natural with gemma-4-e2b-qat-q4_0

Profile `B-vulkan`, skill version 5, run 2026-11-04 00:49.

| group | n | ttft_s_median | total_s_median | gen_tps_median | retried_pct | changed_pct | protected_kept_pct | preamble_pct | length_ratio_median | ai_tells_in | ai_tells_out | tell_free_pct | language floor failures |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | 24 | 0.917 | 4.296 | 13.2 | 4.2 | 75.0 | 94.8 | 0.0 | 0.97 | 12 | 1 | 95.8 | none |
| lang=en | 19 | 0.889 | 4.15 | 13.2 | 0.0 | 84.2 | 98.8 | 0.0 | 0.94 | 12 | 1 | 94.7 | none |
| lang=hi | 3 | 0.845 | 4.442 | 12.0 | 33.3 | 66.7 | 66.7 | 0.0 | 1.0 | 0 | 0 | 100.0 | none |
| lang=hinglish | 2 | 1.28 | 4.395 | 11.1 | 0.0 | 0.0 | 100.0 | 0.0 | 1.0 | 0 | 0 | 100.0 | none |
| set=holdout | 24 | 0.917 | 4.296 | 13.2 | 4.2 | 75.0 | 94.8 | 0.0 | 0.97 | 12 | 1 | 95.8 | none |
