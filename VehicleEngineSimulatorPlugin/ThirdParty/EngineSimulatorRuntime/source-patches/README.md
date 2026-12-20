# KsRacing Engine Simulator source patches

`0001-external-dyno-csv-and-pcm-wav.patch` is a source-level patch for the public Engine Simulator Community Edition source tree matching the `ange-yaghi/engine-sim` `master` layout used during development.

## What this patch adds

When the rebuilt Engine Simulator process starts with the environment variable `KSRACING_ENGINE_SIM_OUTPUT_DIR` set, it creates that directory and writes:

- `engine_sim_audio.wav`: PCM audio obtained from the simulator's existing `Simulator::readAudioOutput()` path. The file is finalized with a RIFF/WAV header when the application shuts down normally.
- `engine_sim_dyno.csv`: samples from the simulator's actual filtered dyno torque and dyno power. The CSV columns are `rpm,torque_nm,power_kw`. Rows are emitted only when the dyno RPM changes by at least 1 RPM, avoiding duplicate RPM rows for the Machine Make Tool importer.

The CSV is written only while the Engine Simulator dyno is enabled. This patch does not fabricate torque, power, or audio data, and it does not replace the normal Engine Simulator audio device.

## Applying and building

Use a clean checkout of the matching Engine Simulator source revision. From that source root:

```text
git apply /path/to/0001-external-dyno-csv-and-pcm-wav.patch
cmake -S . -B build
cmake --build build --config Release --target engine-sim-app
```

The patch has not been compiled in this Linux Sandbox because the upstream application targets Windows and requires its native dependencies/toolchain. The resulting Windows executable must be tested before replacing the bundled runtime.

## Running the patched executable

On Windows, set the output directory before launching the rebuilt executable:

```bat
set KSRACING_ENGINE_SIM_OUTPUT_DIR=C:\Temp\MachineMakeTool\EngineSimulatorOutput
engine-sim-app.exe
```

Enable the Engine Simulator dyno normally. The CSV is updated while the dyno is active; the WAV header is finalized when the process exits normally.

## Deliberate limitations

This is a file-output bridge, not a public IPC implementation. It does not add a command protocol, remote RPM/throttle control, or live PCM streaming into Unreal. Those require a second source patch and a Windows-built runtime. The existing Machine Make Tool can consume a completed valid CSV; live WAV streaming and UE5.9 audio-thread integration remain separate work.

The patch is a source modification of the MIT-licensed Engine Simulator project. Preserve the upstream copyright and MIT license when distributing a binary built from it.
