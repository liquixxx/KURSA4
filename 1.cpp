#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <locale>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

wstring formatDuration(int seconds) {
    int minutes = seconds / 60;
    int rest = seconds % 60;
    wstring result = to_wstring(minutes) + L":";
    if (rest < 10) result += L"0";
    result += to_wstring(rest);
    return result;
}

int readInt(const wstring& prompt, int minValue = 0) {
    int value;

    while (true) {
        wcout << prompt;
        if (wcin >> value && value >= minValue) {
            wcin.ignore(numeric_limits<streamsize>::max(), L'\n');
            return value;
        }

        wcin.clear();
        wcin.ignore(numeric_limits<streamsize>::max(), L'\n');
        wcout << L"Ошибка ввода. Повторите.\n";
    }
}

wstring readLine(const wstring& prompt, bool allowEmpty = false) {
    wstring value;

    while (true) {
        wcout << prompt;
        getline(wcin, value);

        if (allowEmpty || !value.empty()) {
            return value;
        }

        wcout << L"Поле не должно быть пустым.\n";
    }
}

vector<wstring> split(const wstring& line, wchar_t delimiter) {
    vector<wstring> parts;
    wstring current;

    for (wchar_t ch : line) {
        if (ch == delimiter) {
            parts.push_back(current);
            current.clear();
        } else {
            current += ch;
        }
    }

    parts.push_back(current);
    return parts;
}

struct Track {
    wstring name;
    int seconds;

    Track() : seconds(0) {}
    Track(const wstring& n, int s) : name(n), seconds(s) {}
};

class MusicItem {
protected:
    wstring title;
    wstring author;
    int year;

public:
    MusicItem(const wstring& t, const wstring& a, int y)
        : title(t), author(a), year(y) {}

    virtual ~MusicItem() {}

    wstring getTitle() const { return title; }
    wstring getAuthor() const { return author; }
    int getYear() const { return year; }

    virtual int getTotalDuration() const = 0;
    virtual wstring getType() const = 0;
    virtual void print(int number) const = 0;
};

class Single : public MusicItem {
private:
    wstring genre;
    wstring performer;
    int duration;

public:
    Single(const wstring& t, const wstring& a, int y,
           const wstring& g, const wstring& p, int d)
        : MusicItem(t, a, y), genre(g), performer(p), duration(d) {}

    wstring getGenre() const { return genre; }
    wstring getPerformer() const { return performer; }
    int getTotalDuration() const override { return duration; }
    wstring getType() const override { return L"Сингл"; }

    void print(int number) const override {
        wcout << number << L". [Сингл] " << title
              << L" | автор: " << author
              << L" | исполнитель: " << performer
              << L" | год: " << year
              << L" | жанр: " << genre
              << L" | длительность: " << formatDuration(duration) << L"\n";
    }
};

class Album : public MusicItem {
private:
    vector<Track> tracks;

public:
    Album(const wstring& t, const wstring& a, int y)
        : MusicItem(t, a, y) {}

    void addTrack(const Track& track) {
        tracks.push_back(track);
    }

    int getTrackCount() const {
        return (int)tracks.size();
    }

    const vector<Track>& getTracks() const {
        return tracks;
    }

    int getTotalDuration() const override {
        int total = 0;
        for (const Track& track : tracks) {
            total += track.seconds;
        }
        return total;
    }

    wstring getType() const override { return L"Альбом"; }

    void print(int number) const override {
        wcout << number << L". [Альбом] " << title
              << L" | автор: " << author
              << L" | год: " << year
              << L" | треков: " << tracks.size()
              << L" | длительность: " << formatDuration(getTotalDuration()) << L"\n";

        for (size_t i = 0; i < tracks.size(); ++i) {
            wcout << L"   " << i + 1 << L") " << tracks[i].name
                  << L" (" << formatDuration(tracks[i].seconds) << L")\n";
        }
    }
};

class MusicCollection {
private:
    vector<MusicItem*> items;

public:
    ~MusicCollection() {
        clear();
    }

    void add(MusicItem* item) {
        items.push_back(item);
    }

    int size() const {
        return (int)items.size();
    }

    MusicItem* getItem(int index) const {
        if (index < 0 || index >= (int)items.size()) return nullptr;
        return items[index];
    }

    void remove(int index) {
        if (index < 0 || index >= (int)items.size()) return;
        delete items[index];
        items.erase(items.begin() + index);
    }

    void clear() {
        for (MusicItem* item : items) {
            delete item;
        }
        items.clear();
    }

    void printAll() const {
        if (items.empty()) {
            wcout << L"Коллекция пуста.\n";
            return;
        }

        for (size_t i = 0; i < items.size(); ++i) {
            items[i]->print((int)i + 1);
        }
    }

    void sortByYear() {
        sort(items.begin(), items.end(), [](MusicItem* left, MusicItem* right) {
            return left->getYear() < right->getYear();
        });
    }

    void sortByDuration() {
        sort(items.begin(), items.end(), [](MusicItem* left, MusicItem* right) {
            return left->getTotalDuration() < right->getTotalDuration();
        });
    }

    vector<int> findByAuthor(const wstring& author) const {
        vector<int> result;
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i]->getAuthor() == author) {
                result.push_back((int)i);
            }
        }
        return result;
    }

    vector<int> findByTitle(const wstring& title) const {
        vector<int> result;
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i]->getTitle() == title) {
                result.push_back((int)i);
            }
        }
        return result;
    }

    void printStats() const {
        int singles = 0;
        int albums = 0;
        int totalSeconds = 0;

        for (MusicItem* item : items) {
            totalSeconds += item->getTotalDuration();
            if (item->getType() == L"Сингл") {
                ++singles;
            } else {
                ++albums;
            }
        }

        wcout << L"Всего произведений: " << items.size() << L"\n";
        wcout << L"Синглов: " << singles << L"\n";
        wcout << L"Альбомов: " << albums << L"\n";
        wcout << L"Общая длительность: " << formatDuration(totalSeconds) << L"\n";
    }

    bool saveToFile(const string& fileName) const {
        wofstream file(fileName);
        file.imbue(locale(""));

        if (!file.is_open()) return false;

        for (MusicItem* item : items) {
            if (item->getType() == L"Сингл") {
                Single* single = (Single*)item;
                file << L"Сингл;" << single->getTitle() << L";"
                     << single->getAuthor() << L";"
                     << single->getYear() << L";"
                     << single->getGenre() << L";"
                     << single->getPerformer() << L";"
                     << single->getTotalDuration() << L"\n";
            } else {
                Album* album = (Album*)item;
                file << L"Альбом;" << album->getTitle() << L";"
                     << album->getAuthor() << L";"
                     << album->getYear() << L";"
                     << album->getTrackCount() << L"\n";

                for (const Track& track : album->getTracks()) {
                    file << L"Трек;" << track.name << L";" << track.seconds << L"\n";
                }
            }
        }

        return true;
    }

    bool loadFromFile(const string& fileName) {
        wifstream file(fileName);
        file.imbue(locale(""));

        if (!file.is_open()) return false;

        clear();

        wstring line;
        while (getline(file, line)) {
            if (line.empty()) continue;

            vector<wstring> parts = split(line, L';');
            if (parts.empty()) continue;

            if (parts[0] == L"Сингл" && parts.size() >= 7) {
                add(new Single(parts[1], parts[2], stoi(parts[3]),
                               parts[4], parts[5], stoi(parts[6])));
            } else if (parts[0] == L"Альбом" && parts.size() >= 5) {
                Album* album = new Album(parts[1], parts[2], stoi(parts[3]));
                int trackCount = stoi(parts[4]);

                for (int i = 0; i < trackCount && getline(file, line); ++i) {
                    vector<wstring> trackParts = split(line, L';');
                    if (trackParts.size() >= 3 && trackParts[0] == L"Трек") {
                        album->addTrack(Track(trackParts[1], stoi(trackParts[2])));
                    }
                }

                add(album);
            }
        }

        return true;
    }
};

void addSingle(MusicCollection& collection) {
    wstring title = readLine(L"Название: ");
    wstring author = readLine(L"Автор: ");
    int year = readInt(L"Год: ", 1);
    wstring genre = readLine(L"Жанр: ");
    wstring performer = readLine(L"Исполнитель: ");
    int duration = readInt(L"Длительность в секундах: ", 1);

    collection.add(new Single(title, author, year, genre, performer, duration));
    wcout << L"Сингл добавлен.\n";
}

void addAlbum(MusicCollection& collection) {
    wstring title = readLine(L"Название альбома: ");
    wstring author = readLine(L"Автор: ");
    int year = readInt(L"Год: ", 1);

    Album* album = new Album(title, author, year);

    wcout << L"Введите треки. Чтобы закончить, оставьте название пустым.\n";
    while (true) {
        wstring trackName = readLine(L"Название трека: ", true);
        if (trackName.empty()) break;

        int seconds = readInt(L"Длительность трека в секундах: ", 1);
        album->addTrack(Track(trackName, seconds));
    }

    if (album->getTrackCount() == 0) {
        delete album;
        wcout << L"Альбом не добавлен: нет треков.\n";
        return;
    }

    collection.add(album);
    wcout << L"Альбом добавлен.\n";
}

void removeItem(MusicCollection& collection) {
    if (collection.size() == 0) {
        wcout << L"Коллекция пуста.\n";
        return;
    }

    int number = readInt(L"Введите номер для удаления: ", 1);
    if (number > collection.size()) {
        wcout << L"Такого номера нет.\n";
        return;
    }

    collection.remove(number - 1);
    wcout << L"Произведение удалено.\n";
}

void printSearchResults(const MusicCollection& collection, const vector<int>& results) {
    if (results.empty()) {
        wcout << L"Ничего не найдено.\n";
        return;
    }

    for (int index : results) {
        collection.getItem(index)->print(index + 1);
    }
}

void printMenu() {
    wcout << L"\n===== ФОНОТЕКА =====\n";
    wcout << L"1. Добавить сингл\n";
    wcout << L"2. Добавить альбом\n";
    wcout << L"3. Показать коллекцию\n";
    wcout << L"4. Удалить по номеру\n";
    wcout << L"5. Найти по автору\n";
    wcout << L"6. Найти по названию\n";
    wcout << L"7. Сортировать по году\n";
    wcout << L"8. Сортировать по длительности\n";
    wcout << L"9. Статистика\n";
    wcout << L"10. Сохранить в файл\n";
    wcout << L"11. Загрузить из файла\n";
    wcout << L"0. Выход\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    locale::global(locale(""));
    wcin.imbue(locale());
    wcout.imbue(locale());

    MusicCollection collection;

    while (true) {
        printMenu();
        int choice = readInt(L"Выберите пункт: ");

        switch (choice) {
        case 1:
            addSingle(collection);
            break;
        case 2:
            addAlbum(collection);
            break;
        case 3:
            collection.printAll();
            break;
        case 4:
            removeItem(collection);
            break;
        case 5: {
            wstring author = readLine(L"Автор для поиска: ");
            printSearchResults(collection, collection.findByAuthor(author));
            break;
        }
        case 6: {
            wstring title = readLine(L"Название для поиска: ");
            printSearchResults(collection, collection.findByTitle(title));
            break;
        }
        case 7:
            collection.sortByYear();
            wcout << L"Коллекция отсортирована по году.\n";
            break;
        case 8:
            collection.sortByDuration();
            wcout << L"Коллекция отсортирована по длительности.\n";
            break;
        case 9:
            collection.printStats();
            break;
        case 10:
            if (collection.saveToFile("collection.txt")) {
                wcout << L"Данные сохранены в collection.txt.\n";
            } else {
                wcout << L"Не удалось сохранить файл.\n";
            }
            break;
        case 11:
            if (collection.loadFromFile("collection.txt")) {
                wcout << L"Данные загружены из collection.txt.\n";
            } else {
                wcout << L"Не удалось открыть файл.\n";
            }
            break;
        case 0:
            return 0;
        default:
            wcout << L"Такого пункта меню нет.\n";
            break;
        }
    }
}
