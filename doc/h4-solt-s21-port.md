# H4 SOLT / S21 port — preparation
Source: [SAA-2N V2-0.8-bilingual.1](https://github.com/Iu-yang1/NanoVNA-V2-DipStick-Improved/releases/tag/V2-0.8-bilingual.1), commit `7c1154190642ccfa62c63ff00ad4f375e1c7abf4`.
Target baseline: `6f6ea044ef58c2e73f7f2d8ca82597e6973b2888` (NanoVNA-DipStick-cn; upstream DT-1.16).
This branch is the new H4 development home. This initial change adds portable numerical code and host tests only; **not yet connected to production RF acquisition, UI, or storage**.

## Hardware and calibration differences
- H4 F303 uses Si5351/TLV320AIC3204 and native C sweep/DSP; do not port SAA-2N ADC, gain tables, ECAL or C++ hardware state.
- H4 main.c collects one channel per standard, converts O/S/L to Ed/Es/Er in place, and stores five complex arrays (201 points); THRU and isolation use native Et/Ex.
- The SAA-2N forward T/R model uses simultaneous S11/S21 observations at OPEN, SHORT and THRU, plus LOAD reflection; seven complex arrays at 201 points alone need 11256 B, exceeding the H4 10240 B slot before metadata.
- hardware.h and the F303 linker reserve seven 10 KiB slots; fixed RAM limit is 32 KiB; firmware limit 186368 B. Do not enlarge properties_t, shift flash boundaries, or reinterpret old slots without a versioned migration and measured budgets.
- The new C header preserves the difference-form S11 solve, complex leakage slope/intercept, THRU normalization and optional enhanced response with nonzero reference mismatch. S21 is forward T/R only, not full 12-term calibration.
- The existing H4 native UI has SOL-only calibration, portrait layouts, starter/imported calibration support. Imported/starter slots must never be represented as measured SOLT.

## Integration stages
1. P0: compare native channel normalization, acquisition timing, harmonic boundaries and sweep mask; capture both channels per standard and correlate a complete same-grid sweep, preserving native DSP and power settings. Check available RAM and flash from map and actual sizeof properties_t.
2. P0: design versioned storage, evaluate compact precomputed coefficients and/or separate versioned extension, retaining 201 points and seven slots where feasible. A reduced-point or changed-slot alternative requires explicit measurement and migration tradeoff review. Preserve stock import, existing checksums, SD backup/restore, starter slots and rollback; never mark an incomplete SOL as SOLT.
3. P0: integrate calibration and interpolation, standard validation, explicit SOL-only fallback, selection by complete coverage/quality and source origin. Compare native and SAA-2N synthetic models including nonideal THRU, singular standards, leakage, mismatched DUT and range changes. Never double-apply native correction or electrical delay.
4. P1: H4 portrait S21 workspace, seven formats, dual markers, bandwidth/Q/ripple, rejection, group delay, reference normalization and S11/S21 overlay. Reuse dt_screens/dt_ui/dt_gfx and existing measured buffer; stale or incomplete sweep cannot update results. Keep H/Lite and F variants unchanged unless separately scoped.
5. P2: bilingual H4 strings and font budget (current fork Chinese changes target Lite); UI simulator, H4 ARM link/map, existing multi-target CI, storage migration and hardware tests with THRU, known attenuator, coax, filter and OPEN/SHORT/LOAD. Report actual error and repeatability, not just simulator success.

## Acceptance now
Host tests are added to tools/host_tests.sh: test_h4_solt and test_h4_transmission. Production integration and actual H4 RF verification are separate milestones. Existing SAA-2N release and source remain untouched.
