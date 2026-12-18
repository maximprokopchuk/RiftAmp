# Neural Amp Modeler files in RIFT

[English manual](../README.md) · [Руководство на русском](../README.ru.md) · [По-русски](#поддержка-nam)

Use a mono `.nam` capture you have permission to use. Start with low monitoring volume. Capture levels vary widely. If a capture includes a microphone and cabinet, try disabling the additional cabinet in RIFT. For a direct amp capture, keep a cabinet or an impulse response in the chain.

## Compatibility

[Source/Nam.h](../Source/Nam.h) reads UTF-8 JSON with model versions 0.5.x through 0.7.x. The file's architecture and layer settings determine compatibility.

| Architecture | Supported configurations |
|---|---|
| WaveNet | Classic Standard, Lite, Feather and Nano. Mono conditioning, causal dilated convolutions, residual and skip paths, optional gates. Supports fixed or per-layer kernels, legacy heads and nested causal output heads. |
| SlimmableContainer | Uses the final, full-size submodel if it is supported. The A2 example from NAM Core works this way. |
| LSTM | Mono input and output, up to 4 recurrent layers with up to 32 hidden units each. |
| Linear | Mono FIR, up to 8,192 coefficients, optional bias. |

The reader handles Tanh, ReLU, LeakyReLU, Sigmoid, SiLU, Identity, Softsign and standard Hardtanh. Unsupported configurations include separate condition DSP, grouped convolutions, FiLM, blended gates, a post-stack network, ConvNet, Sequential and multichannel captures.

The reader accepts up to 8 MiB, 65,536 weights per selected model and 32 JSON levels. Resource limits include 100,000 array and object entries, 4,096 keys and 2,097,152 WaveNet history samples across channels. WaveNet supports up to 8 stacks of 64 layers, 32 channels per stack, kernels up to 32 and dilations up to 65,536. Large models may exceed the available CPU budget even within these limits.

## Signal and timing

- One `rift::Nam` instance processes one channel. Call `load(data, size, hostRate, error)` away from the audio thread, then hand the prepared instance to the renderer. A failed load preserves the previous model. Recreate it when the host rate changes.
- WaveNet initializes delay lines to the steady state for silence. LSTM starts from the saved states and processes half a second of silence during loading. `tick(x)` runs without allocations, file access or locking.
- Host and model rates from 32 to 192 kHz are supported. A missing model rate defaults to 48 kHz. At equal rates, the reader adds zero samples of latency. At different rates, two windowed-sinc filters convert to and from the training rate. `latencySamples()` reports the converter delay in host samples, equal to `2 × ceil(12 × max(1, hostRate / modelRate))`. The delay is 24 samples at 44.1 kHz or 48 samples at 96 kHz for a 48 kHz capture. Timing already present in a capture remains part of its sound.
- The model receives the supplied sample level. The reader applies the learned weights and output scale directly. It ignores optional gain and loudness metadata. It zeros non-finite samples and bounds extreme output to ±16 before downstream processing.

## Verification

[Tests/nam.cpp](../Tests/nam.cpp) generates deterministic fixtures for all four classic WaveNet widths. It exercises gated residual paths, LSTM, FIR tap order, invalid inputs, preservation after a failed load, converter impulse timing, passband error, alias rejection and 30 rate pairs. The optional argument is the path to an existing NAM Core `example_models` directory. The test only reads local files.

On Linux with JUCE 8.0.10 checked out next to this repository, run the following from the repository root.

```sh
mkdir -p build-out
core=../JUCE-8.0.10/modules/juce_core
c++ -O2 -std=c++17 -DNDEBUG -include Build/Config.h -I"$core/.." \
  Tests/nam.cpp "$core/juce_core.cpp" "$core/juce_core_CompilationTime.cpp" \
  -pthread -ldl -lrt -o build-out/nam-test
build-out/nam-test
# Optional external examples
build-out/nam-test /path/to/NeuralAmpModelerCore/example_models
```

The reference checkpoints use independent float32 NumPy calculations with input `x[i] = ((73*i + 17) % 263 - 131) / 1024`. WaveNet prepends 16,000 silent samples, multiplies row-major kernels against shifted input matrices and sums each stack's activated skip outputs. LSTM prepends 24,000 silent samples at 48 kHz. Both discard the silent prefix and compare frames 0, 1, 16, 63, 511, 1023, 2048, 4095 and 8191. The absolute tolerance is 0.000005.

## References and rights

RIFT's independent C++17 reader uses JUCE Core and the [RIFT license](../LICENSE). The file format and external verification fixtures are documented by [Steven Atkinson's NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore/tree/98e6836298529c130241c3a54fc990a2c841f3ec) ([MIT license](https://github.com/sdatkinson/NeuralAmpModelerCore/blob/98e6836298529c130241c3a54fc990a2c841f3ec/LICENSE)). The [trainer](https://github.com/sdatkinson/neural-amp-modeler/blob/v0.10.0/nam/train/core.py) defines the four classic WaveNet sizes. RIFT does not distribute NAM Core, the trainer or their example captures. Model authors set their own usage and redistribution terms.

## Поддержка NAM

Выбирай монофонические файлы `.nam` с разрешением на использование. Начни с небольшой громкости. У разных моделей уровень сигнала может сильно отличаться. Если автор модели уже записал кабинет с микрофоном, попробуй отключить кабинет RIFT. Для прямого выхода усилителя обычно нужен кабинет или импульсный отклик.

Поддерживаются классические WaveNet Standard, Lite, Feather и Nano, монофонические LSTM и Linear, а также совместимый полноразмерный вариант из SlimmableContainer. Для новых конфигураций важны конкретные слои. Ограничения перечислены в таблице выше. Максимальный размер файла составляет 8 МиБ.

При одинаковой частоте дискретизации сессии и модели загрузчик не добавляет задержку. Для модели 48 кГц в сессии 44,1 кГц преобразование добавляет 24 отсчёта, а в сессии 96 кГц — 48 отсчётов. Это около половины миллисекунды. Файлы без указанной частоты считаются моделями 48 кГц.
