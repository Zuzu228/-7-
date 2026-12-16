#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <cstdio>
#include <io.h>
#include <fcntl.h>

using namespace std;

class Hero {
private:
    wstring name;
    int maxHp;
    int hp;
    int attack;
    int armor;
    bool defending;

public:
    Hero(const wstring& heroName, int heroHp, int heroAttack, int heroArmor) {
        setName(heroName);
        setMaxHp(heroHp);
        setAttack(heroAttack);
        setArmor(heroArmor);
        defending = false;
    }

    virtual ~Hero() {
    }

    wstring getName() const { return name; }
    int getMaxHp() const { return maxHp; }
    int getHp() const { return hp; }
    int getAttack() const { return attack; }
    int getArmor() const { return armor; }
    bool isAlive() const { return hp > 0; }

    void setName(const wstring& value) {
        if (value.empty() || value.size() > 20) {
            throw L"имя должно быть от 1 до 20 символов";
        }
        name = value;
    }

    void setMaxHp(int value) {
        if (value < 1 || value > 500) {
            throw L"здоровье должно быть от 1 до 500";
        }
        maxHp = value;
        hp = value;
    }

    void setAttack(int value) {
        if (value < 1 || value > 100) {
            throw L"атака должна быть от 1 до 100";
        }
        attack = value;
    }

    void setArmor(int value) {
        if (value < 0 || value > 50) {
            throw L"броня должна быть от 0 до 50";
        }
        armor = value;
    }

    void setHp(int value) {
        if (value < 0 || value > maxHp) {
            throw L"текущее здоровье в файле неверное";
        }
        hp = value;
    }

    void setDefending(bool value) { defending = value; }

    int takeDamage(int damage) {
        if (defending) {
            damage = damage / 2;
        }
        if (damage < 1) {
            damage = 1;
        }
        hp = hp - damage;
        if (hp < 0) {
            hp = 0;
        }
        return damage;
    }

    void printInfo() const {
        wcout << L"[" << getClassName() << L"] " << name << L" | HP: " << hp << L"/" << maxHp
            << L" | Атака: " << attack << L" | Броня: " << armor;
    }

    virtual wstring getClassName() const = 0;
    virtual wstring getTypeCode() const = 0;
    virtual int calculateDamage(const Hero& target) const = 0;
    virtual unique_ptr<Hero> clone() const = 0;
};

class Warrior : public Hero {
public:
    Warrior(const wstring& heroName, int heroHp, int heroAttack, int heroArmor)
        : Hero(heroName, heroHp, heroAttack, heroArmor) {
    }

    wstring getClassName() const override { return L"Воин"; }
    wstring getTypeCode() const override { return L"warrior"; }

    int calculateDamage(const Hero& target) const override {
        int power = getAttack();
        if (getHp() * 2 < getMaxHp()) {
            power = power + power / 2;
        }
        return power - target.getArmor();
    }

    unique_ptr<Hero> clone() const override { return make_unique<Warrior>(*this); }
};

class Archer : public Hero {
public:
    Archer(const wstring& heroName, int heroHp, int heroAttack, int heroArmor)
        : Hero(heroName, heroHp, heroAttack, heroArmor) {
    }

    wstring getClassName() const override { return L"Лучник"; }
    wstring getTypeCode() const override { return L"archer"; }

    int calculateDamage(const Hero& target) const override {
        return getAttack() - target.getArmor() / 2;
    }

    unique_ptr<Hero> clone() const override { return make_unique<Archer>(*this); }
};

class Mage : public Hero {
public:
    Mage(const wstring& heroName, int heroHp, int heroAttack, int heroArmor)
        : Hero(heroName, heroHp, heroAttack, heroArmor) {
    }

    wstring getClassName() const override { return L"Маг"; }
    wstring getTypeCode() const override { return L"mage"; }

    int calculateDamage(const Hero& target) const override {
        return getAttack();
    }

    unique_ptr<Hero> clone() const override { return make_unique<Mage>(*this); }
};

unique_ptr<Hero> createHero(int type, const wstring& name, int hp, int attack, int armor) {
    switch (type) {
    case 1:
        return make_unique<Warrior>(name, hp, attack, armor);
    case 2:
        return make_unique<Archer>(name, hp, attack, armor);
    case 3:
        return make_unique<Mage>(name, hp, attack, armor);
    default:
        throw L"неизвестный класс героя";
    }
}

unique_ptr<Hero> createHeroByCode(const wstring& code, const wstring& name, int hp, int attack, int armor) {
    if (code == L"warrior") {
        return createHero(1, name, hp, attack, armor);
    }
    if (code == L"archer") {
        return createHero(2, name, hp, attack, armor);
    }
    if (code == L"mage") {
        return createHero(3, name, hp, attack, armor);
    }
    throw L"в файле неизвестный класс героя";
}

struct BattleState {
    bool active = false;
    int round = 1;
    bool enemyDefendedLast = false;
    unique_ptr<Hero> player;
    unique_ptr<Hero> enemy;
};

string toUtf8(const wstring& text) {
    string result;
    for (wchar_t symbol : text) {
        unsigned int code = static_cast<unsigned int>(symbol);
        if (code < 0x80) {
            result += static_cast<char>(code);
        }
        else if (code < 0x800) {
            result += static_cast<char>(0xC0 | (code >> 6));
            result += static_cast<char>(0x80 | (code & 0x3F));
        }
        else {
            result += static_cast<char>(0xE0 | ((code >> 12) & 0x0F));
            result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
            result += static_cast<char>(0x80 | (code & 0x3F));
        }
    }
    return result;
}

wstring fromUtf8(const string& text) {
    wstring result;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char first = static_cast<unsigned char>(text[i]);
        if (first < 0x80) {
            result += static_cast<wchar_t>(first);
            i += 1;
        }
        else if ((first & 0xE0) == 0xC0 && i + 1 < text.size()) {
            result += static_cast<wchar_t>(((first & 0x1F) << 6) | (text[i + 1] & 0x3F));
            i += 2;
        }
        else if ((first & 0xF0) == 0xE0 && i + 2 < text.size()) {
            result += static_cast<wchar_t>(((first & 0x0F) << 12) | ((text[i + 1] & 0x3F) << 6) | (text[i + 2] & 0x3F));
            i += 3;
        }
        else {
            throw L"файл сохранения повреждён";
        }
    }
    return result;
}

enum class JsonType { Null, Bool, Number, Text, Array, Object };

struct JsonValue {
    JsonType type = JsonType::Null;
    bool boolValue = false;
    int number = 0;
    wstring text;
    vector<JsonValue> items;
    vector<wstring> keys;
    vector<JsonValue> values;

    const JsonValue& get(const wstring& key) const {
        for (size_t i = 0; i < keys.size(); i++) {
            if (keys[i] == key) {
                return values[i];
            }
        }
        throw L"в файле нет нужного поля";
    }

    int getInt(const wstring& key) const {
        const JsonValue& value = get(key);
        if (value.type != JsonType::Number) {
            throw L"в файле ожидалось число";
        }
        return value.number;
    }

    bool getBool(const wstring& key) const {
        const JsonValue& value = get(key);
        if (value.type != JsonType::Bool) {
            throw L"в файле ожидалось true или false";
        }
        return value.boolValue;
    }

    wstring getText(const wstring& key) const {
        const JsonValue& value = get(key);
        if (value.type != JsonType::Text) {
            throw L"в файле ожидалась строка";
        }
        return value.text;
    }
};

class JsonParser {
private:
    wstring text;
    size_t position;

    void skipSpaces() {
        while (position < text.size() && (text[position] == L' ' || text[position] == L'\n'
            || text[position] == L'\r' || text[position] == L'\t')) {
            position++;
        }
    }

    wchar_t next() {
        skipSpaces();
        if (position >= text.size()) {
            throw L"файл сохранения обрезан";
        }
        return text[position];
    }

    void expect(wchar_t symbol) {
        if (next() != symbol) {
            throw L"ошибка в формате файла сохранения";
        }
        position++;
    }

    bool readWord(const wstring& word) {
        if (text.compare(position, word.size(), word) == 0) {
            position += word.size();
            return true;
        }
        return false;
    }

    wstring parseString() {
        expect(L'"');
        wstring result;
        while (true) {
            if (position >= text.size()) {
                throw L"файл сохранения обрезан";
            }
            wchar_t symbol = text[position++];
            if (symbol == L'"') {
                return result;
            }
            if (symbol == L'\\' && position < text.size()) {
                wchar_t escaped = text[position++];
                if (escaped == L'n') {
                    result += L'\n';
                }
                else if (escaped == L't') {
                    result += L'\t';
                }
                else if (escaped == L'u' && position + 4 <= text.size()) {
                    result += static_cast<wchar_t>(stoi(text.substr(position, 4), nullptr, 16));
                    position += 4;
                }
                else {
                    result += escaped;
                }
            }
            else {
                result += symbol;
            }
        }
    }

    JsonValue parseValue() {
        JsonValue value;
        wchar_t symbol = next();
        if (symbol == L'{') {
            value.type = JsonType::Object;
            position++;
            if (next() == L'}') {
                position++;
                return value;
            }
            while (true) {
                value.keys.push_back(parseString());
                expect(L':');
                value.values.push_back(parseValue());
                if (next() == L'}') {
                    position++;
                    return value;
                }
                expect(L',');
            }
        }
        if (symbol == L'[') {
            value.type = JsonType::Array;
            position++;
            if (next() == L']') {
                position++;
                return value;
            }
            while (true) {
                value.items.push_back(parseValue());
                if (next() == L']') {
                    position++;
                    return value;
                }
                expect(L',');
            }
        }
        if (symbol == L'"') {
            value.type = JsonType::Text;
            value.text = parseString();
            return value;
        }
        if (symbol == L'-' || (symbol >= L'0' && symbol <= L'9')) {
            size_t used = 0;
            value.type = JsonType::Number;
            value.number = stoi(text.substr(position), &used);
            position += used;
            return value;
        }
        if (readWord(L"true")) {
            value.type = JsonType::Bool;
            value.boolValue = true;
            return value;
        }
        if (readWord(L"false")) {
            value.type = JsonType::Bool;
            value.boolValue = false;
            return value;
        }
        if (readWord(L"null")) {
            return value;
        }
        throw L"ошибка в формате файла сохранения";
    }

public:
    JsonParser(const wstring& source) : text(source), position(0) {
    }

    JsonValue parse() {
        JsonValue result = parseValue();
        skipSpaces();
        if (position != text.size()) {
            throw L"лишние символы в конце файла";
        }
        return result;
    }
};

wstring escapeJson(const wstring& text) {
    wstring result;
    for (wchar_t symbol : text) {
        if (symbol == L'"' || symbol == L'\\') {
            result += L'\\';
            result += symbol;
        }
        else if (symbol == L'\n') {
            result += L"\\n";
        }
        else if (symbol == L'\t') {
            result += L"\\t";
        }
        else {
            result += symbol;
        }
    }
    return result;
}

wstring heroToJson(const Hero& hero) {
    wstringstream json;
    json << L"{\"type\": \"" << hero.getTypeCode() << L"\", \"name\": \"" << escapeJson(hero.getName())
        << L"\", \"maxHp\": " << hero.getMaxHp() << L", \"hp\": " << hero.getHp()
        << L", \"attack\": " << hero.getAttack() << L", \"armor\": " << hero.getArmor() << L"}";
    return json.str();
}

unique_ptr<Hero> heroFromJson(const JsonValue& value) {
    unique_ptr<Hero> hero = createHeroByCode(value.getText(L"type"), value.getText(L"name"),
        value.getInt(L"maxHp"), value.getInt(L"attack"), value.getInt(L"armor"));
    hero->setHp(value.getInt(L"hp"));
    return hero;
}

void saveGame(const vector<unique_ptr<Hero>>& heroes, const BattleState& battle) {
    wstringstream json;
    json << L"{\n    \"heroes\": [\n";
    for (size_t i = 0; i < heroes.size(); i++) {
        json << L"        " << heroToJson(*heroes[i]);
        if (i + 1 < heroes.size()) {
            json << L",";
        }
        json << L"\n";
    }
    json << L"    ],\n    \"battle\": {\n        \"active\": " << (battle.active ? L"true" : L"false");
    if (battle.active) {
        json << L",\n        \"round\": " << battle.round
            << L",\n        \"enemyDefendedLast\": " << (battle.enemyDefendedLast ? L"true" : L"false")
            << L",\n        \"player\": " << heroToJson(*battle.player)
            << L",\n        \"enemy\": " << heroToJson(*battle.enemy);
    }
    json << L"\n    }\n}\n";

    ofstream file("save.json", ios::binary);
    if (!file.is_open()) {
        throw L"не удалось создать файл save.json";
    }
    file << toUtf8(json.str());
}

void loadGame(vector<unique_ptr<Hero>>& heroes, BattleState& battle) {
    ifstream file("save.json", ios::binary);
    if (!file.is_open()) {
        throw L"файл save.json не найден, сначала сохраните игру";
    }
    stringstream buffer;
    buffer << file.rdbuf();
    string content = buffer.str();
    if (content.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        content.erase(0, 3);
    }

    JsonParser parser(fromUtf8(content));
    JsonValue root = parser.parse();

    vector<unique_ptr<Hero>> loadedHeroes;
    const JsonValue& heroList = root.get(L"heroes");
    for (size_t i = 0; i < heroList.items.size(); i++) {
        loadedHeroes.push_back(heroFromJson(heroList.items[i]));
    }
    if (loadedHeroes.size() < 2) {
        throw L"в сохранении меньше 2 героев";
    }

    BattleState loadedBattle;
    const JsonValue& battleJson = root.get(L"battle");
    loadedBattle.active = battleJson.getBool(L"active");
    if (loadedBattle.active) {
        loadedBattle.round = battleJson.getInt(L"round");
        loadedBattle.enemyDefendedLast = battleJson.getBool(L"enemyDefendedLast");
        loadedBattle.player = heroFromJson(battleJson.get(L"player"));
        loadedBattle.enemy = heroFromJson(battleJson.get(L"enemy"));
        if (loadedBattle.round < 1 || !loadedBattle.player->isAlive() || !loadedBattle.enemy->isAlive()) {
            throw L"неверное состояние боя в файле";
        }
    }

    heroes = move(loadedHeroes);
    battle = move(loadedBattle);
}

bool trySaveGame(const vector<unique_ptr<Hero>>& heroes, const BattleState& battle) {
    try {
        saveGame(heroes, battle);
        wcout << L"Игра сохранена в файл save.json.\n";
        return true;
    }
    catch (const wchar_t* error) {
        wcout << L"Не удалось сохранить игру: " << error << L".\n";
        return false;
    }
}

bool tryLoadGame(vector<unique_ptr<Hero>>& heroes, BattleState& battle) {
    try {
        loadGame(heroes, battle);
        wcout << L"Игра загружена из файла save.json.\n";
        return true;
    }
    catch (const wchar_t* error) {
        wcout << L"Не удалось загрузить игру: " << error << L".\n";
    }
    catch (const logic_error&) {
        wcout << L"Не удалось загрузить игру: файл сохранения повреждён.\n";
    }
    return false;
}

wstring readLine(const wstring& prompt) {
    wcout << prompt;
    wstring line;
    if (!getline(wcin, line)) {
        throw runtime_error("ввод завершён");
    }
    return line;
}

int readInt(const wstring& prompt, int minValue, int maxValue) {
    while (true) {
        try {
            wstring line = readLine(prompt);
            size_t position = 0;
            int value = stoi(line, &position);
            if (line.find_first_not_of(L" \r", position) != wstring::npos) {
                throw invalid_argument("лишние символы");
            }
            if (value < minValue || value > maxValue) {
                throw out_of_range("вне диапазона");
            }
            return value;
        }
        catch (const logic_error&) {
            wcout << L"Ошибка: введите целое число от " << minValue << L" до " << maxValue << L".\n";
        }
    }
}

void printHeroes(const vector<unique_ptr<Hero>>& heroes, int excluded) {
    for (int i = 0; i < static_cast<int>(heroes.size()); i++) {
        if (i != excluded) {
            wcout << i + 1 << L". ";
            heroes[i]->printInfo();
            wcout << L"\n";
        }
    }
}

int chooseHero(const vector<unique_ptr<Hero>>& heroes, int excluded) {
    printHeroes(heroes, excluded);
    wcout << L"0. Назад\n";
    while (true) {
        int number = readInt(L"Введите номер: ", 0, static_cast<int>(heroes.size()));
        if (number == 0) {
            return -1;
        }
        if (number - 1 != excluded) {
            return number - 1;
        }
        wcout << L"Этот герой уже выбран, выберите другого.\n";
    }
}

void finishBattle(BattleState& battle, bool playerWon) {
    if (playerWon) {
        wcout << L"\nПОБЕДА! Вы выиграли бой!\n";
    }
    else {
        wcout << L"\nПОРАЖЕНИЕ! Вы проиграли сражение. Игра окончена.\n";
    }
    battle.active = false;
    battle.player.reset();
    battle.enemy.reset();
}

void runBattle(vector<unique_ptr<Hero>>& heroes, BattleState& battle) {
    wcout << L"\nБОЙ: " << battle.player->getName() << L" против " << battle.enemy->getName() << L"\n";

    while (battle.active) {
        Hero& player = *battle.player;
        Hero& enemy = *battle.enemy;
        wcout << L"\nРаунд " << battle.round << L"\nВы:       ";
        player.printInfo();
        wcout << L"\nСоперник: ";
        enemy.printInfo();
        wcout << L"\n1 - Атаковать\n2 - Защищаться (урон по вам меньше в 2 раза)\n3 - Сохранить игру\n4 - Загрузить игру\n0 - Сдаться\n";
        int action = readInt(L"Ваше действие: ", 0, 4);

        switch (action) {
        case 0:
            finishBattle(battle, false);
            return;
        case 3:
            if (trySaveGame(heroes, battle)) {
                wcout << L"После загрузки бой продолжится с раунда " << battle.round << L".\n";
            }
            continue;
        case 4:
            if (tryLoadGame(heroes, battle) && !battle.active) {
                wcout << L"В сохранении нет начатого боя, возврат в главное меню.\n";
                return;
            }
            continue;
        }

        bool enemyDefends = enemy.getHp() * 100 <= enemy.getMaxHp() * 30 && !battle.enemyDefendedLast;
        player.setDefending(action == 2);
        enemy.setDefending(enemyDefends);

        if (action == 2) {
            wcout << player.getName() << L" защищается.\n";
        }
        if (enemyDefends) {
            wcout << enemy.getName() << L" защищается.\n";
        }
        if (action == 1) {
            int damage = enemy.takeDamage(player.calculateDamage(enemy));
            wcout << player.getName() << L" атакует и наносит " << damage << L" урона.\n";
        }
        if (enemy.isAlive() && !enemyDefends) {
            int damage = player.takeDamage(enemy.calculateDamage(player));
            wcout << enemy.getName() << L" атакует и наносит " << damage << L" урона.\n";
        }
        if (action == 2 && enemyDefends) {
            wcout << L"Оба героя защищаются, урона нет.\n";
        }

        player.setDefending(false);
        enemy.setDefending(false);
        battle.enemyDefendedLast = enemyDefends;
        battle.round++;

        if (!enemy.isAlive()) {
            finishBattle(battle, true);
        }
        else if (!player.isAlive()) {
            finishBattle(battle, false);
        }
    }
}

void startGame(vector<unique_ptr<Hero>>& heroes, BattleState& battle) {
    wcout << L"\nВЫБОР ГЕРОЯ\n";
    int playerIndex = chooseHero(heroes, -1);
    if (playerIndex < 0) {
        return;
    }
    wcout << L"\nВЫБОР СОПЕРНИКА\n";
    int enemyIndex = chooseHero(heroes, playerIndex);
    if (enemyIndex < 0) {
        return;
    }
    battle.active = true;
    battle.round = 1;
    battle.enemyDefendedLast = false;
    battle.player = heroes[playerIndex]->clone();
    battle.enemy = heroes[enemyIndex]->clone();
    runBattle(heroes, battle);
}

unique_ptr<Hero> readHero() {
    while (true) {
        try {
            int type = readInt(L"Класс (1 - Воин, 2 - Лучник, 3 - Маг): ", 1, 3);
            wstring name = readLine(L"Имя: ");
            int hp = readInt(L"Здоровье (1-500): ", 1, 500);
            int attack = readInt(L"Атака (1-100): ", 1, 100);
            int armor = readInt(L"Броня (0-50): ", 0, 50);
            return createHero(type, name, hp, attack, armor);
        }
        catch (const wchar_t* error) {
            wcout << L"Ошибка: " << error << L". Введите данные заново.\n";
        }
    }
}

void manageHeroes(vector<unique_ptr<Hero>>& heroes) {
    while (true) {
        wcout << L"\nУПРАВЛЕНИЕ ПЕРСОНАЖАМИ\n1 - Показать всех\n2 - Создать\n3 - Изменить\n4 - Удалить\n0 - Назад\n";
        int choice = readInt(L"Ваш выбор: ", 0, 4);
        int index = -1;
        switch (choice) {
        case 0:
            return;
        case 1:
            printHeroes(heroes, -1);
            break;
        case 2:
            heroes.push_back(readHero());
            wcout << L"Персонаж создан.\n";
            break;
        case 3:
            index = chooseHero(heroes, -1);
            if (index >= 0) {
                heroes[index] = readHero();
                wcout << L"Персонаж изменён.\n";
            }
            break;
        case 4:
            try {
                if (heroes.size() <= 2) {
                    throw L"на арене должно остаться минимум 2 персонажа";
                }
                index = chooseHero(heroes, -1);
                if (index >= 0) {
                    heroes.erase(heroes.begin() + index);
                    wcout << L"Персонаж удалён.\n";
                }
            }
            catch (const wchar_t* error) {
                wcout << L"Нельзя удалить: " << error << L".\n";
            }
            break;
        }
    }
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);

    vector<unique_ptr<Hero>> heroes;
    BattleState battle;

    try {
        heroes.push_back(make_unique<Warrior>(L"Ратибор", 120, 18, 6));
        heroes.push_back(make_unique<Archer>(L"Ярослава", 95, 20, 3));
        heroes.push_back(make_unique<Mage>(L"Велимир", 80, 24, 1));

        while (true) {
            wcout << L"\nАРЕНА ГЕРОЕВ\n1 - Выбрать героя и начать бой\n2 - Управление персонажами\n3 - Сохранить игру\n4 - Загрузить игру\n0 - Выход\n";
            int choice = readInt(L"Ваш выбор: ", 0, 4);
            switch (choice) {
            case 1:
                startGame(heroes, battle);
                break;
            case 2:
                manageHeroes(heroes);
                break;
            case 3:
                trySaveGame(heroes, battle);
                break;
            case 4:
                if (tryLoadGame(heroes, battle) && battle.active) {
                    wcout << L"Продолжаем сохранённый бой с раунда " << battle.round << L".\n";
                    runBattle(heroes, battle);
                }
                break;
            case 0:
                wcout << L"До встречи на арене!\n";
                return 0;
            }
        }
    }
    catch (const wchar_t* error) {
        wcout << L"\nОшибка: " << error << L"\n";
    }
    catch (const exception&) {
        wcout << L"\nВвод завершён. Программа закрыта.\n";
    }

    return 0;
}
