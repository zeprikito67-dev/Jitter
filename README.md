# Jitter Click Buffer (Geode, GD 2.2091, Android ARM64)

## Build (Android ARM64)
**Opcao A - GitHub Actions (mais facil, sem NDK local):** suba a pasta num repo e rode o workflow `Build Geode Mod`; baixe o `.geode` em Artifacts.

**Opcao B - local:** instale Geode CLI + SDK v6 (`geode sdk install`, `geode sdk install-binaries`), Android NDK (`geode sdk install-ndk` / variavel ANDROID_NDK_ROOT) e rode na pasta do mod:
`geode build --platform android64`  (gera `yourname.jitter-click-buffer.geode`)

## Instalacao
1. Instale o Geode Launcher (Android) com GD 2.2091 e Geode v6.x.
2. Copie o `.geode` para `/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/`
3. Abra o jogo pelo Geode Launcher. Configure em Geode > Mods > Jitter Click Buffer > Settings.
