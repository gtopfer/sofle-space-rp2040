# Sofle Space RP2040

Firmware Vial para um Sofle split com dois controladores **Pro Micro RP2040**, dois OLEDs de **128 × 32** montados na vertical e LEDs endereçáveis sob as teclas. O projeto usa a definição `sofle/rev1` com o conversor `rp2040_ce`.

![Prévia dos OLEDs do Sofle. À esquerda, hora, data, camada e PPM. À direita, uma nave cruza um campo de estrelas.](art/previa-sofle-nave.gif)

No display esquerdo, a hora em formato **HH:MM** e a data em **DD/MM** vêm do Mac. A camada ativa e as palavras por minuto (PPM) são calculadas pelo teclado. No direito, a nave ganha velocidade conforme a digitação. Depois de **7 segundos** sem digitar, o cenário para e os motores apagam. Após **60 segundos** de inatividade, os dois OLEDs e a iluminação entram em standby.

## Teclas e encoders

O [mapa das quatro camadas](firmware/space_rgb/keymap.c) e a [definição do Vial](firmware/space_rgb/vial.json) fazem parte do firmware. O [Vial](https://vial.rocks/) também permite ajustar as teclas e os encoders pelo USB.

| Camada | Botão | Giro anti-horário | Giro horário | Clique |
| --- | --- | --- | --- | --- |
| Principal | Esquerdo | Diminui o brilho | Aumenta o brilho | Sorteia um efeito de iluminação |
| Principal | Direito | Diminui o volume | Aumenta o volume | Alterna o mudo |
| Segunda | Direito | — | — | Alterna entre reproduzir e pausar |

O sorteio escolhe entre oito efeitos e evita repetir o efeito atual. O Vial expõe a iluminação RGB na aba **Lighting**. A segunda camada usa o índice **1**, pois a principal é a camada **0**.

## Instalar o firmware

Veja o arquivo `.uf2` em [Releases](https://github.com/gtopfer/sofle-space-rp2040/releases). O mesmo arquivo é usado nas duas metades.

1. Salve seu layout no Vial. Para manter uma cópia recuperável do firmware instalado, use [Picotool](https://github.com/raspberrypi/picotool) em BOOTSEL.
2. Com o USB desconectado, separe o cabo entre as metades.
3. Conecte uma das metades segurando **BOOT/BOOTSEL**. Copie o `.uf2` para **RPI-RP2** e aguarde o reinício.
4. Repita na outra metade. Desconecte o USB, una as metades e ligue o USB na esquerda.

A instalação foi testada em um Sofle artesanal que já usava a definição Vial `sofle/rev1`. Outras placas Sofle podem usar pinagem, controladores ou displays diferentes.

## Sincronizar hora e data no macOS

Com as ferramentas de linha de comando do Xcode instaladas, execute na raiz do repositório:

```sh
./macos/install-clock.sh
```

O script compila o utilitário e instala um LaunchAgent do usuário. Um único processo residente envia hora e data local por USB aproximadamente a cada cinco segundos, sem abrir um processo novo a cada atualização. O firmware só acende os displays por atividade do teclado, então a sincronização funciona durante o standby. Até receber a primeira atualização, o display mostra `--:--` e `--/--`.

Para testar uma única sincronização:

```sh
"$HOME/Library/Application Support/Sofle/sync-clock" --once
```

## Compilar e editar

Instale o [ambiente QMK](https://docs.qmk.fm/newbs_getting_started) com o compilador `arm-none-eabi-gcc` no `PATH`. Depois execute:

```sh
./scripts/build.sh
```

O script baixa a [revisão fixada do Vial-QMK](firmware/qmk-revision), instala os submódulos do checkout e gera `.build/sofle-rev1-rp2040-space-rgb.uf2`. Ele usa um checkout próprio do projeto.

- [firmware/space_rgb/](firmware/space_rgb/) contém o mapa de teclas, a definição Vial, a renderização dos OLEDs e os controles de iluminação.
- [art/](art/) contém a arte da nave, as fontes de pixel e a [prévia do gatinho](art/previa-sofle.gif), a primeira versão da animação.
- [macos/](macos/) contém o sincronizador de hora e data e seu instalador.

Para modificar a nave ou o layout da prévia, edite os geradores em `art/` e rode:

```sh
python3 art/generate_space_preview.py
```

O gerador atualiza a prévia e o cabeçalho de sprites usado no firmware.

## Licença

[GPL-2.0-or-later](LICENSE). O projeto usa [Vial-QMK](https://github.com/vial-kb/vial-qmk) e a definição do [Sofle de Josef Adamčík](https://github.com/josefadamcik/SofleKeyboard).
