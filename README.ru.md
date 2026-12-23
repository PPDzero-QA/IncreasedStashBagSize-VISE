# Increased Stash Bag Size — версия для VISE
<img width="1344" height="756" alt="image" src="https://github.com/user-attachments/assets/6f3c13c0-0ae6-49e7-9207-c5c8220d1d39" />

[English](README.md) | **Русский**

Сумка для краденого в сюжетном режиме GTA VI вмещает намного больше лута: полоска заполнения почти не растёт.
Цены лута и шанс выпадения не меняются. Работает за Джейсона и Люсию. Всегда включён, без меню и настроек.

Порт мода [IncreasedStashBagSize](https://github.com/Peron4TheWin/IncreasedStashBagSize) от Peron4TheWin
(плагин для ViceHook) на [VISE](https://github.com/letilav0/VISE) в виде нативного VISE-плагина.

## Требования

- GTA VI, билд **1.0.2.1** (PE timestamp `1794606036`)
- [VISE](https://github.com/letilav0/VISE) с C ABI **1.6 или новее** (хуки функций), Windows x64

## Установка

1. Скачайте zip из [Releases](../../releases).
2. Скопируйте `00_IncreasedStashBagSize.asi` в папку **`plugins/`** рядом с `.exe` раннера
   (там, где лежит `vise_core.dll`).
3. Если стоит старая версия для ViceHook (`IncreasedStashBagSize.asi` в `mods/`), удалите её.

Префикс `00_` нужен, чтобы VISE загружал этот плагин первым (см. [совместимость](#совместимость)).

Проверьте `vise.log` или консоль VISE:

| Строка | Что значит |
| :--- | :--- |
| `IncreasedStashBagSize: installed: ...` | Мод работает. |
| `... no hook (status 6) ...` | Ту же функцию раньше изменил другой мод, см. [совместимость](#совместимость). |
| `... game build timestamp ...` | Билд игры не 1.0.2.1. |
| `... no function hooks ...` | Слишком старый VISE (нужен ABI 1.6+). |

## Совместимость

- **ExtendedShops** перехватывает ту же функцию игры через MinHook. Если он загрузится первым, VISE не
  поставит хук этого мода. VISE загружает `plugins/` по алфавиту, поэтому оставьте префикс `00_`:
  тогда этот мод встаёт первым, а хук ExtendedShops выстраивается поверх него.
  Проверено вместе: VISE 0.9.8, ExtendedShops 1.2.1, игра 1.0.2.1.
- В VISE одну функцию может перехватить только один плагин. Если другой VISE-мод уже перехватил
  эту функцию, в логе будет `another plugin already hooks this handler`.

## Зачем понадобился порт

Слой совместимости VISE с ViceHook не поддерживает `hookInstall`/`hookRemove`, поэтому оригинальный
`.asi` под VISE не может поставить хук. Эта версия использует собственный API хуков VISE
(`register_hook`), логика та же.

## Как это работает

Вместимость сумки считается по категориям объёма предметов. Плагин перехватывает обработчик натива
`ITEMDATABASE::_ITEMDATABASE_DOES_ITEM_HAVE_ANY_TAG` (хэш `0x3B4847F6025E2FB2`, `base + 0x03E8CA20`).
В запросе категории лута из 19 записей, которым пользуется сумка, предмет получает категорию 0 — самую
маленькую по объёму. При выгрузке плагина VISE снимает хук сам.

## Сборка

Windows, Visual Studio 2022 или Build Tools for Visual Studio 2022 с компонентом
«Разработка классических приложений на C++».

```bat
build.bat                          rem при необходимости скачает VISE в ..\VISE
build.bat C:\src\VISE\sdk\include  rem или укажите готовую копию VISE
```

Результат: `bin\IncreasedStashBagSize.asi`. Можно собрать и через CMake:
`cmake -S . -B build -A x64 -DVISE_SDK_INCLUDE_DIR=<VISE>\sdk\include`.

GitHub Actions собирает мод при каждом push. Тег `v*` публикует релиз с zip-архивом.

## Авторы

- Оригинальный мод и исследование: [Peron4TheWin](https://github.com/Peron4TheWin/IncreasedStashBagSize)
- Script extender: [VISE](https://github.com/letilav0/VISE)

## Лицензия

MIT, см. [LICENSE](LICENSE).
