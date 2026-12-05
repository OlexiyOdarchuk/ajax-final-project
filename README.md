# Industrial IO Gateway (Raspberry Pi 5)

Шлюз опитує АЦП MCP3008 (SPI), датчик температури й вологості SHT31 (I2C), далекомір HC-SR04 і дві кнопки (GPIO), фільтрує значення та віддає їх по REST. Жовтим світлодіодом можна керувати з мережі.

## Документи

- [Design document](docs/design.pdf)
- [Схема підключення](docs/schematic.pdf)
- [Device tree overlay](dts/iogw-overlay.dts)
- [Збірка та прошивка](br2-external/README.md)
- [Готовий образ SD-картки](https://github.com/OlexiyOdarchuk/ajax-final-project/releases/tag/v1.0)

## Структура

| Тека | Вміст |
|---|---|
| `code/gateway-daemon` | демон `iogwd` на C: єдиний, хто працює із залізом |
| `code/gateway-api` | REST API на Flask |
| `code/tests` | тести, що працюють без плати |
| `br2-external` | Buildroot: defconfig, пакети, rootfs overlay |
| `dts` | device tree overlay |
| `expansion_board` | плата розширення (KiCad) |
| `case` | корпус (FreeCAD, STL) |
| `plans` | опис задуму |

## API

```sh
curl http://iogw.local:8080/api/v1/data
curl -X PUT -H 'Content-Type: application/json' -d '{"on": true}' http://iogw.local:8080/api/v1/outputs/yellow
```

## Тести

Потрібні `gcc`, libgpiod 2 і [uv](https://docs.astral.sh/uv/): Python-залежності він ставить сам.

```sh
uv run --project code/gateway-api code/tests/test_gateway.py
```
