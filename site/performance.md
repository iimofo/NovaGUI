# Performance

Measure release builds on a quiet desktop. Run `novagui_widget_gallery --benchmark`, then add `--legacy` for comparison. The gallery warms 24 frames and averages 120 synchronized frames. The GPU timer is asynchronous. CPU record and submission time excludes parts of the frame loop.

| Windows run | CPU ms | GPU ms | Frame ms |
| --- | ---: | ---: | ---: |
| Phase 5 Core | 0.804 | 0.172 | 1.441 |
| Phase 7 Core | 0.825 | 0.178 | 1.458 |
| Phase 7 Core with read-only bridge | 0.864 | 0.175 | 1.543 |
| Phase 5 Legacy | 1.526 | 0.182 | 1.798 |
| Phase 7 Legacy | 1.577 | 0.179 | 1.841 |

Phase 7 reports the median of five run means per metric on Windows with the NVIDIA 617.42 driver. The read-only run has no client traffic. The benchmark loop records semantic nodes but skips the normal bridge pump after startup. Treat these as workload observations. A fresh Phase 5 build measured 1.500 ms per Core frame. Startup through first GPU completion took a median 225.6 ms for that build and 294.8 ms for the candidate. A timing probe localized much of the difference to waiting after the first swap. The cause remains open.

Cache models, retain layout trees, reuse textures and avoid rebuilding filters each frame. Use visible-row ranges. Keep profiling disabled when finished. Swap interval one limits presentation rate. Idle applications still redraw to handle animation, caret timing and queued input.
