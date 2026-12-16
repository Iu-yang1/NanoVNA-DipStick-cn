# H4 SOLT / S21 migration

Source: SAA-2N V2-0.8-bilingual.1, 7c1154190642ccfa62c63ff00ad4f375e1c7abf4. H4 baseline 6f6ea04 (DT-1.16). H4-only macro DT_H4_SOLT; native Si5351/TLV320AIC3204 and sweep/DSP retained.

## Calibration and compatibility
- Forward T/R SOLT, not full two-port 12-term correction. Capture both channels at OPEN, SHORT, THRU, and reflection at LOAD. Correct raw reflection and leakage before native delay and renormalization.
- Retain the 7 x 10 KiB slots, properties_t geometry and float32 complex storage. Seven raw groups at 143 calibration points occupy 1001 of 1005 available complex positions. Use 201 measurement points, interpolate calibration by frequency with harmonic boundary handling. Legacy SOL retains 201 calibration points. Reduced calibration sampling density is a deliberate trade-off, not lossless 201-point calibration.
- New magic 0x534f4c54 and status bit 11 distinguish complete packed records; legacy records retain their magic. No slot address or struct size change. New firmware reads legacy; old firmware will reject packed records. Back up old slots before overwriting or downgrading. Invalid or incomplete standards are not saved.
- The UI distinguishes SOLT, partial range coverage, legacy SOL and uncalibrated data. Imported/starter slots are not marked measured SOLT.

## S21 and localization
Advanced > S21 Transmission: seven formats, dual markers, magnitude overlay, bandwidth/Q, ripple/range, delay aperture, electrical delay, forward response, reference normalization, band selection and existing themes. Advanced > Language persists in unused config mode bit 15; reuses former H4 CJK bitmap assets (OFL license included). English fallback for untranslated strings. No additional large RAM buffer.

## Acceptance P0–P4
Host math (normal and fast-math), packed records and actual data_storage.c flash simulation, legacy golden UI plus focused SOLT/S21 UI simulation, H4 ARM build/link and 186368/32768 byte limits, non-H4 regression builds, tooling audit. Physical RF measurements explicitly excluded by owner. Simulator uses synthetic acquisition; actual RF accuracy not certified. Do not claim acceptance until results for the final commit are available.

## SAA-2N feature parity follow-up
Compared against source 7c11541 (dt/dt_ui.c, dt/dt_screens.c, dt/dt_transmission.h). H4 now exposes arbitrary start/stop and center/span via frequency keypad, 51/101/201 measurement points, 1/2/4/8 complex acquisitions per point, HOLD/RUN and single complete sweep, reference trace with 0.01 dB precision and pointwise normalization, peak/minimum and selected marker peak, absolute filter analysis with marker interval ripple/rejection, calibrated/raw mode, explicit seven-slot current-range SOLT, delay presets and direct main-menu entry. Reference reserves 404 bytes at the end of the existing drawing arena only while saved; frequency, point count, calibration, averaging or delay changes invalidate it. Acquisition uses original H4 DSP path, not SAA-2N hardware code. Calibration remains 143 points. H4 native USB commands are retained; SAA-2N USB transport is not copied. UI and antenna analysis compile for size; H4 function alignment is 4 bytes instead of 16; RF DSP stays -O2. Synthetic acquisition in the simulator tests UI state and numerical readouts, not physical measurement accuracy.

The follow-up also exposes an explicit second-marker enable/disable key. The H4 default build uses -Os for non-hot modules; main, dsp, vna_math, si5351, tlv320aic3204, lcd and dt_gfx keep -O2 with function alignment of 4 bytes. This is a build-size choice, not a change to RF correction or flash layout.

H4 main.c is now compiled for size outside its explicit DT_HOT functions. Sweep, ADC ISR, per-point complex averaging, frequency setting and packed SOLT correction keep -O2; dsp, vna_math, clocks/audio codec and rendering remain -O2. This saves USB-shell and configuration code without discarding S21 features.

## SOLT-only workflow and numerical audit
H4 creates new calibrations only through ordered OPEN/SHORT/LOAD/THRU, in the portrait UI and USB cal commands. Existing native legacy SOL slots remain readable (including factory starter approximations); Lite is unchanged. Raw forward T/R correction is algebraically identical to SAA-2N 7c11541; standard separation and leakage-subtracted THRU use the same squared magnitude floor 1e-20. Both ER modes replay THRU to unity, invalid/nonfinite data do not advance or enable calibration, and exact rounded integer-Hz calibration knots are selected directly. Calibration forces complex-ratio sampling even if a diagnostic USB sample mode was selected. The 143-point raw-record format is unchanged. This is a forward model, not a full bidirectional 12-term VNA calibration. No RF accuracy certification is claimed.

The shared interpolation selector is also tested for exact knots, both sides of harmonic transitions, an unsampled harmonic regime and endpoint clamping. Legacy SOL no longer applies invented S21 tracking; stored native legacy THRU is still readable. The independent complex-double regression spans 1,000 forward-model cases, both response modes. Calibration slot verification failure disables the failed calibration rather than reporting it as active.

The record assembly and standard validity function is shared by the firmware and simulator, so duplicate-standard and THRU fault injection runs the same packing/validation implementation as physical acquisition (the ADC itself remains a simulator substitute).

Blank H4 installations no longer auto-write the historical approximate SOL starter records; users perform a real four-standard calibration. Existing legacy slots and imported backups remain readable, and NanoVNA-H Lite keeps its original starter behavior.
