# Behaviour of the r7 candidate

See the [versioned AT reference](AT-reference-r7.md) for command-by-command behaviour, including changes from r6.

The reference is the Windows Standard 56000 bps Modem command sequence and the [Conexant AT reference, S95 on page 137](https://www.arcelect.com/IML56_modem_AT_commands.pdf#page=137). The modem is a simulator. No analogue modulation, error correction or modem compression is negotiated.

## Windows modem diagnostics

Use these as standalone lines with the usual AT prefix. Echo, quiet and numeric results follow the existing interpreter. AT+GMI, AT+GMM and AT+GMR report manufacturer, model and revision from ATI4, ATI0 and ATI3. A trailing question mark is accepted. +FCLASS and #CLS accept =? for capability, ? for the current class or =0 to select data. Both queries return 0. Requesting other classes gives ERROR. These are the narrow data-only capabilities used by the simulator. No fax, voice, country profile, or other services are implied.

For modem-owned serial diagnostics see [AT$STATUS](status.md). Keep the serial terminal closed during dial-up and avoid a second monitoring open. Query before dialling or after genuine hangup.

## Windows startup

```text
AT&FE0V1&C1&D2S95=47S0=0
OK
ATS7=60L0M1&K3N1X3
OK
ATS95?
047
OK
ATDT01865123123
+MCR: NONE
+MRR: 57600
+ER: NONE
+DR: NONE
CONNECT 57600
```

Blank lines are omitted. The probe compares the actual serial bytes including CR and LF. Setting S95 to 47 requests extended results. The default is zero. Scripts should wait for CONNECT or the optional PPP banner. A physical Windows dialler has yet to be tested with the new extended lines. L0 through L3 and M0 through M3 affect the active settings. They are silent.

| S95 bit | Behaviour |
| --- | --- |
| 0 | Report the simulated line rate. W2 also selects this rate. The MVP fixes both rates at 57600. |
| 1 | ARQ suffix requires negotiated error correction. It stays absent. |
| 2 | Report modulation NONE and the simulated rate. |
| 3 | Report error correction NONE. |
| 5 | Report compression NONE. |
| 4, 6, 7 | Retain the bit on readback with no extra output. |

W1 enables all three information groups. Q1 suppresses final results and call progress. V0 uses numeric results. X0 uses plain CONNECT. None of these last three modes emits verbose extended connection lines. Q1 permits requested information such as ATI and register readback. Q2 retains upstream's simplified behaviour.

## Interpreter

- S0 through S30 and S95 accept decimal values from 0 through 255. Queries use three decimal digits. Undefined register numbers outside those banks, missing values and out-of-range values give ERROR. Several legacy in-bank registers only hold a value. S1 is a live ring count. Reserve S3, S4 and S5 for compatible command delimiters and editing characters.
- AT, echo, quiet, numeric results, basic dialling, A/ repeat, busy numbers, incoming answer and hangup retain the upstream command style. Compounds evaluate left to right. A later error can leave preceding commands in effect. Unsupported vendor commands can still be ignored for compatibility.
- In data mode, a quiet interval before and after three S2 characters enters command mode. S12 sets the guard in units of 20 ms. A valid sequence stays out of the data stream. Extra or interrupted characters pass through in order. An incomplete sequence waits up to the existing one-second inter-character timeout. S2 above 127 disables escape matching. ATO resumes an active call with a CONNECT indication. ATO without carrier gives NO CARRIER. ATH gives one final OK in verbose mode. DTR hangup is asynchronous.
- With -Z, the simulator bypasses Telnet detection. The VM checks two complete byte ranges, starting with 0xff, through IP232 and a local echo server. The simulator retains the previous list of BUSY aliases supplied by the caller of tcpser. No new call services, dial tones or line shaping were added.

See [controls](controls.md) and [profiles](profiles.md) for &C, &D, &K, &V, &F, &W, &Y and Z. ATI responses are editable labels. They do not report measurements.
