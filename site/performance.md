# Performance

Measure release builds on a quiet desktop. Run `novagui_widget_gallery --benchmark`, then add `--legacy` for comparison. The gallery warms 24 frames and averages 120 synchronized frames. The GPU timer is asynchronous. CPU record and submission time excludes parts of the frame loop.

| Windows run | CPU ms | GPU ms | Frame ms |
| --- | ---: | ---: | ---: |
| Phase 5 Core | 0.804 | 0.172 | 1.441 |
| Phase 7 Core | 0.847 | 0.177 | 1.533 |
| Phase 7 Core with read-only bridge | 1.004 | 0.183 | 1.753 |
| Phase 5 Legacy | 1.526 | 0.182 | 1.798 |
| Phase 7 Legacy | 1.552 | 0.179 | 1.856 |

Phase 7 reports the median of three run means per metric on Windows with the NVIDIA 617.42 driver. The read-only run has no client traffic. The benchmark loop records semantic nodes but skips the normal bridge pump after startup. Treat these as workload observations. See the release report for limitations.

Cache models, retain layout trees, reuse textures and avoid rebuilding filters each frame. Use visible-row ranges. Keep profiling disabled when finished. Swap interval one limits presentation rate. Idle applications still redraw to handle animation, caret timing and queued input.
