# VELVET — reverb vocal que respira con la frase

Plugin VST3 gratuito para Windows (Fase 2: interfaz genérica).

- **Respiración (0–100 %)**: 0 = reverb normal. Más alto = mientras cantas solo suena una placa corta; al acabar la frase el hall crece y florece.
- **Mezcla**, **Decay** (hall), **Pre-delay**, **Tono**.
- **Retención** (ms): una pausa más corta que esto no cuenta como final de frase.
- **Floración** (ms): lo que tarda el hall en abrirse en la pausa.

Motor en `Source/VelvetDSP.h` (sin dependencias). Basado en VocalPlate 0.22.
Compilación de Windows: GitHub Actions (`.github/workflows/build-windows.yml`), descarga en la pestaña Actions → artefacto `VELVET-VST3-Windows`.
Instalación: copiar `VELVET.vst3` a `C:\Program Files\Common Files\VST3\`.

JUCE 8 (licencia Starter: gratis para plugins gratuitos).
