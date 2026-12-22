# Tasks

## 1. Preserve bench context

- [x] 1.1 Create an experiment journal linked from the README. Seed it from the design and bench log. Cross-check the two-board comparison, clock-only result, foam-free failure, pause timings and truncated serial record against the original evidence.
- [x] 1.2 Record the build environments, effective SDK settings, USB-only wiring, controlled scene, radio and client conditions. Verify the default viewer and reference capture target build independently and document rollback.

## 2. Measure capture independently of transmission

- [x] 2.1 Add a separate diagnostic target with board-timed phases and isolated capture. Verify startup logs identify the build and boot, invalid credentials fail closed and no secrets appear in output.
- [ ] 2.2 Add one-second capture, scheduling and memory summaries. Test known timestamp sequences including duplicates, zero frames and long gaps. Verify buffers return on every exit path.
- [ ] 2.3 Provide netbook HTTP and ping collection and a serial log procedure. Test counts, latency percentiles, loss, timeout handling and reset separation with sample data. Verify a stalled browser cannot hold up phase changes.
- [ ] 2.4 Run the single-buffer VGA control on USB. Journal all three phases and compare them against the screening criteria. Identify the first failing stage or proceed to streaming if healthy.

## 3. Isolate the cause

- [ ] 3.1 If no-video stalls recur, compare three alternating restart and control pairs with equal buffer hold times. Verify 60 seconds of post-release frame progression and HTTP results for each completed run. Otherwise record why restart testing is unnecessary.
- [ ] 3.2 For unresolved capture failures, compare VGA with QVGA, then PSRAM with internal DRAM at QVGA. Log frame gaps, DMA configuration, allocation failures and latency or cite the evidence for skipping this branch.
- [ ] 3.3 Run applicable clock, quality and buffer comparisons from the performance plan one variable at a time. Record measured size, rate and latency changes or why each comparison was deferred.
- [ ] 3.4 Review residual stalls against link loss, available retries, driver errors and task runtime. If needed, compare isolated camera affinity builds and verify placement. Record supporting and contradictory evidence or the reason for stopping.
- [ ] 3.5 If capture remains slow on a responsive network, compare bright and dim scenes at fixed settings. Record measured frame intervals or why exposure testing was unnecessary.

## 4. Verify and hand back to the baseline

- [ ] 4.1 Screen the best VGA candidate across three cold boots and repeat on viewer channel 11. Record all phase outcomes, fresh frame gaps and failures or document why no candidate reached this stage.
- [ ] 4.2 Exercise 60 seconds of moving VGA video on the netbook if viable. Compare capture, completed transmission, displayed motion, latency and send duration. If blocked, record the failing stage and missing evidence.
- [ ] 4.3 If writes alone cause stalls, compare a bounded latest-frame handoff with the existing sender. Verify buffer ownership, frame age and recovery on disconnect or record why the change was unnecessary.
- [ ] 4.4 Publish a reproducible candidate and matched control results or an unresolved blocker with the next test. Verify the journal includes rollback steps, the installed build and a link back to baseline task 4.1. Leave viewer acceptance and power qualification pending.
