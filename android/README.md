# Drill Z no Android (NÃO TESTADO)

Estes arquivos montam o APK com o mesmo código C++ (`../src`). Nada aqui foi compilado nem rodado: ajustes de versão do NDK/Gradle e do build do raylib
para Android costumam ser necessários na primeira vez. Se algo falhar, me mande a mensagem de erro.

Requisitos: Android Studio (ou SDK + NDK 26.1.10909125 + CMake 3.22.1) e Gradle 8.7+.

1. `./prepare_assets.sh` copia `../assets` para `app/src/main/assets/assets`.
2. Abra a pasta `android/` no Android Studio e rode, ou use `gradle :app:assembleDebug` (APK de teste).
3. Assinado: preencha `DRILLZ_*` em `gradle.properties` (arquivo `drill_z_signkey.p12`) e use `:app:assembleRelease` / `:app:bundleRelease`.

Pontos de atenção no celular: desempenho (esqueleto dos zumbis é calculado na CPU), tamanho do APK (~10 MB de assets compactados), save em
`internalDataPath` do app, toque (joystick + botões) só foi validado em teste sem janela.
