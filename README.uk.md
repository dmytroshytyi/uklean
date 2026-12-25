<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

**Українська** · [Français](README.md) · [English](README.en.md)

# uklean

uklean перетворює українські твердження на код Lean 4. Компілятор мовою C17 за допомогою словника ВЕСУМ розпізнає слова та зв’язки між ними. Lean перевіряє, які висновки випливають із побудованої моделі. Переконайтеся, що модель правильно передає зміст тексту.

Автор — Dmytro Shytyi

## Арифметика вечора

<a href="https://github.com/dmytroshytyi/uklean"><img src="demo/ArithmetiqueDuSoir.svg#uk" width="100%" alt="У будинку навпроти засвічується одне вікно, потім ще три, п’ять, сім… Світяться всі сто, а погляд вирізняє одне."></a>

[Читати вірш строфа за строфою й переглянути доведення в Lean 4](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#uk)

## [Відкрити майстерню](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)

Якщо raw.githack.com показує попередження, натисніть **Open the page**. Введіть власний текст українською або вставте цей приклад.

> В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?

Олена отримує 5 яблук і тепер має **17**. Замініть друге речення на `Олена віддала Оксані 5 яблук.` Змінилися лише закінчення імен, а ролі помінялися. Тепер Олена віддає 5 яблук і в неї залишається **7**.

Майстерня створює код у браузері. Щоб перевірити його онлайн, виберіть «Виконати в Lean Playground».

## Робота без інтернету в Linux x86-64

Завантажте `uklean-linux-x86_64` з [GitHub Releases](https://github.com/dmytroshytyi/uklean/releases/latest). Звірте результат команди `sha256sum uklean-linux-x86_64` з опублікованою контрольною сумою. Для кешу потрібно 2 ГіБ.

```sh
chmod +x uklean-linux-x86_64
./uklean-linux-x86_64 atelier
```

Відкрийте [локальну майстерню](http://127.0.0.1:8765/). Lean перевіряє код на вашому комп’ютері. Щоб зупинити сервер, натисніть Ctrl+C.

## Збирання з вихідного коду

Для Ubuntu 24.04 x86-64 потрібно 6 ГБ вільного місця та пакунки `build-essential git python3 libssl-dev curl bzip2 zstd`.

```sh
git clone --recurse-submodules=tiers/dict_uk --shallow-submodules https://github.com/dmytroshytyi/uklean.git
cd uklean
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
make test-don
```

Команда `make test-don` перевіряє відповідь **17** і те, що uklean відхиляє змінене доведення. Щоб запустити локальну майстерню після збирання, виконайте `make atelier`.

## Додаткові матеріали

- [Приклади для майстерні](docs/atelier.md) · [Власні правила](docs/relations.md)
- [Термінал і служба Linux](docs/distribution.md) · [Архітектура](docs/architecture.md) · [Тести](docs/validation.md) (посібники французькою)

Вихідний код і документація проєкту поширюються за [ліцензією Apache-2.0](LICENSE). Для [даних ВЕСУМ](docs/vesum.md) діє окрема ліцензія **CC BY-NC-SA 4.0**. Див. [відомості про авторство](NOTICE) та [ліцензії залежностей](docs/dependances.md).
