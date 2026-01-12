# CC+

Учебный интерпретатор C++-подобного языка, написанный на C++.

## Содержимое репозитория

- `cpp_interpreter_project/` - лексер, парсер, AST, интерпретатор и точка входа сборки.
- `cpp_interpreter_project/tests/` - примеры программ `.ccp` для интерпретатора.

## Сборка

```sh
g++ -std=c++23 cpp_interpreter_project/main.cpp cpp_interpreter_project/lexer.cpp cpp_interpreter_project/parser.cpp cpp_interpreter_project/interpreter.cpp -o cpp_interpreter_project/cpp_interpreter
```

## Запуск

```sh
./cpp_interpreter_project/cpp_interpreter
```

По запросу укажите файл `.ccp`, например:

```
cpp_interpreter_project/tests/basic.ccp
```

## Поддерживаемый поднабор языка

- Типы: `int`, `float`, `string`, `bool`
- Операторы: объявления, присваивания, `if/else`, `while`, `for`, блоки `{}`
- Ввод/вывод: `cout << expr << expr;`, `cin >> var >> var;`
- Выражения: `+ - * / %`, сравнения, `&& || !`, скобки, конкатенация строк через `+`
- Расширение файлов: `.ccp`

## Примечание

Это учебный интерпретатор, а не полноценная реализация C++.
