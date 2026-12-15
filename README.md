# ecmc_plugin_fft

FFT analysis of [ECMC](https://github.com/anderssandstrom/ecmc) data using the bundled [KissFFT](https://github.com/mborgerding/kissfft) library. Configure through [ecmccfg](https://github.com/anderssandstrom/ecmccfg).

Supported sources include EtherCAT PDOs (including oversampled arrays), motion data and PLC variables, for example `ec0.s1.AI_1`, `ax1.actpos` or `plcs.plc0.static.sineval`.

## Quick start

Load the EPICS module, configure an FFT instance and load its records before IOC initialization:

```iocsh
require ecmc_plugin_fft
epicsEnvSet("FFT_CONFIG","SOURCE=ax1.actpos;NFFT=1024;MODE=TRIGG;ENABLE=0;")
${SCRIPTEXEC} ${ecmccfg_DIR}loadPlugin.cmd "PLUGIN_ID=0,FILE=${ecmc_plugin_fft_DIR}lib/${EPICS_HOST_ARCH}/libecmc_plugin_fft.so,CONFIG='${FFT_CONFIG}'"
dbLoadRecords("ecmcPluginFFT.template","P=${ECMC_PREFIX},INDEX=0,NELM=1024")
epicsEnvUnset(FFT_CONFIG)
```

Use an existing data source and an unused ECMC plugin ID; adjust the library path to your installation if necessary. Each FFT instance has its own zero-based FFT index, independent of the ECMC plugin ID, and dedicated asyn port `PLUGIN.FFT<index>`.

After startup, enable and trigger a measurement (replace the IOC prefix):

```bash
caput IOC_TEST:Plugin-FFT0-Enable 1
caput IOC_TEST:Plugin-FFT0-Trigg 1
```

## Configuration

Options are separated by semicolons.

| Option | Default | Description |
| --- | --- | --- |
| `SOURCE` | Required | ECMC data item |
| `NFFT` | 4096 | Number of samples per FFT; powers of two are efficient, but not mandatory |
| `RATE` | ECMC cycle rate | Acquisition rate in Hz before oversampling |
| `MODE` | TRIGG | TRIGG (single measurement) or CONT (repeated measurements) |
| `ENABLE` | 0 | Enable acquisition and calculation |
| `SCALE` | 1.0 | Input scaling factor |
| `RM_DC` | 0 | Remove mean from input |
| `RM_LIN` | 0 | Remove linear trend using least squares |
| `BREAKTABLE` | None | Name of an EPICS breaktable, loaded before use; conversion precedes scaling |
| `DBG_PRINT` | 0 | Debug printing; avoid in RT operation |

For an accurate frequency axis, choose a RATE that divides the ECMC cycle rate exactly (e.g. 100, 250 or 500 Hz at 1 kHz). The effective data rate for an oversampled source also includes the number of samples per callback.

For N samples at effective sample rate Fs, frequency resolution is Fs/N. The spectrum contains floor(N/2)+1 bins, from DC to the highest nonnegative frequency. Amplitudes use abs(FFT)/N without doubling positive-frequency bins: a bin-centred sine of amplitude A has a peak of A/2 (excluding DC and Nyquist).

## Operation and real-time considerations

- The RT acquisition callback collects raw samples. Preprocessing, FFT computation and waveform publication run in a low-priority worker.
- Scalar asyn callbacks are dispatched by the worker, approximately every 100 ms and around FFT calculations. Each instance uses its own asyn port.
- Acquisition pauses while the worker processes a full buffer; continuous mode is not gap-free.
- Triggered mode requires enable and a new trigger for each measurement. Continuous mode starts another acquisition after processing.
- Keep debug printing disabled in production. Breaktable conversion and PLC commands that clear buffers can add RT work. Avoid clearing or retriggering while a measurement is being processed.

## EPICS interface

Records are provided by `ecmcPluginFFT.template`. The prefix below is `<IOC>:Plugin-FFT<index>-`.

| Record suffix | Description |
| --- | --- |
| `Enable` | Enable acquisition (0/1) |
| `Trigg` | Trigger measurement (1) |
| `Mode-RB` | Mode with readback (1=CONT, 2=TRIGG) |
| `stat` | Status (0=invalid, 1=idle, 2=acquiring, 3=calculating) |
| `Source` | Data source |
| `NFFT` | Configured sample count |
| `SampleRate-Act` | Effective sample rate in Hz |
| `BuffIdAct` | Buffer sample count |
| `Raw-Data-Act` | Raw samples after input conversion/scaling |
| `PreProc-Data-Act` | Preprocessed samples |
| `Spectrum-Amp-Act` | FFT amplitude |
| `Spectrum-X-Axis-Act` | Frequency axis in Hz |
| `Title` | Plot title |

Set waveform NELM to at least NFFT. Use `asynReport` to inspect FFT ports; their parameters are not part of the main ECMC asyn port.

## PLC interface

| Function | Description |
| --- | --- |
| `fft_enable(index, enable)` | Enable or disable acquisition |
| `fft_trigg(index)` | Clear buffers and trigger a measurement |
| `fft_clear(index)` | Clear buffers |
| `fft_mode(index, mode)` | Select operating mode |
| `fft_stat(index)` | Read status |

Constants: `fft_CONT=1`, `fft_TRIGG=2`, `fft_NO_STAT=0`, `fft_IDLE=1`, `fft_ACQ=2`, `fft_CALC=3`.

## Examples and visualization

The [legacy IOC example](iocsh/test_plugin_FFT.script) demonstrates two instances and a [PLC sine generator](iocsh/plc/plc_no_ec_fft_sin.plc). Adapt its installation paths and module versions before use.

| Raw PLC sine | FFT spectrum |
| --- | --- |
| ![Raw 5 Hz sine](docs/ecmcPLC5HzRAW.png) | ![FFT of 5 Hz sine](docs/ecmcPLC5HzFFT.png) |

The legacy FFT and waveform GUIs are available through [ecmccomgui](https://github.com/anderssandstrom/ecmccomgui); see [tools](tools/README.md). They use Python, PyEpics, PyQt5, NumPy and Matplotlib.

![FFT control and plots](docs/gui/ecmcFFTMainGui.png)

## Build and test

Build using the PSI EPICS module build system (`GNUmakefile`, C++17) against the installed ECMC and EPICS versions.

Standalone numerical regression tests require only a C++17 compiler (GCC by default):

```bash
bash tests/run.sh
```

[GitHub Actions](https://github.com/anderssandstrom/ecmc_plugin_fft/actions) runs these tests automatically. They exercise the FFT algorithm, not the full IOC integration.

The [SIMSLIT integration suite](https://github.com/anderssandstrom/ecmccfg/tree/v11.2.4_RC1/tests/integration/slit) includes default-enabled FFT tests for a deterministic sine spectrum, frequency-axis scaling and repeated triggering. On the plugin integration branch of [ecmc_engineering](https://github.com/anderssandstrom/ecmc_engineering/tree/feature/plugin-integration-tests), initialize the submodules and run:

```bash
./run_slit_tests.py --image ecmc-dev:local-plugins --case fft --loop both
```

Use `--prebuilt` to reuse the built image or `--no-fft` to exclude FFT from the slit suite.
