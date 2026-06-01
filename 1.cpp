#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")

using namespace std;

wstring formatDuration(int seconds) {
    int minutes = seconds / 60;
    int rest = seconds % 60;
    wstring result = to_wstring(minutes) + L":";
    if (rest < 10) result += L"0";
    result += to_wstring(rest);
    return result;
}

wstring getWindowTextDynamic(HWND hWnd) {
    int length = GetWindowTextLengthW(hWnd);
    if (length <= 0) return L"";

    vector<wchar_t> buffer(length + 1);
    GetWindowTextW(hWnd, buffer.data(), length + 1);
    return wstring(buffer.data());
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
    virtual wstring getInfo() const = 0;
    virtual wstring getFullInfo() const = 0;
};

class Single : public MusicItem {
private:
    wstring genre;
    int duration;

public:
    Single(const wstring& t, const wstring& a, int y, const wstring& g, int d)
        : MusicItem(t, a, y), genre(g), duration(d) {}

    wstring getGenre() const { return genre; }
    int getTotalDuration() const override { return duration; }
    wstring getType() const override { return L"Сингл"; }

    wstring getInfo() const override {
        return L"[Сингл] " + title + L" | " + author + L" | " +
               to_wstring(year) + L" | " + formatDuration(duration) + L" | " + genre;
    }

    wstring getFullInfo() const override {
        return L"Тип: Сингл\r\nНазвание: " + title +
               L"\r\nАвтор: " + author +
               L"\r\nГод: " + to_wstring(year) +
               L"\r\nЖанр: " + genre +
               L"\r\nДлительность: " + formatDuration(duration);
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

    wstring getInfo() const override {
        return L"[Альбом] " + title + L" | " + author + L" | " +
               to_wstring(year) + L" | " + formatDuration(getTotalDuration()) +
               L" (" + to_wstring(tracks.size()) + L" тр.)";
    }

    wstring getFullInfo() const override {
        wstring info = L"Тип: Альбом\r\nНазвание: " + title +
                       L"\r\nАвтор: " + author +
                       L"\r\nГод: " + to_wstring(year) +
                       L"\r\nДлительность: " + formatDuration(getTotalDuration()) +
                       L"\r\nТреки:\r\n";

        for (size_t i = 0; i < tracks.size(); ++i) {
            info += L"  " + to_wstring(i + 1) + L". " + tracks[i].name +
                    L" (" + formatDuration(tracks[i].seconds) + L")\r\n";
        }

        return info;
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

    void getStats(int& singles, int& albums, int& totalSeconds) const {
        singles = 0;
        albums = 0;
        totalSeconds = 0;

        for (MusicItem* item : items) {
            totalSeconds += item->getTotalDuration();
            if (item->getType() == L"Сингл") {
                ++singles;
            } else {
                ++albums;
            }
        }
    }

    bool saveToFile(const wstring& fileName) const {
        FILE* file = _wfopen(fileName.c_str(), L"w, ccs=UTF-8");
        if (!file) return false;

        for (MusicItem* item : items) {
            if (item->getType() == L"Сингл") {
                Single* single = (Single*)item;
                fwprintf(file, L"Сингл;%ls;%ls;%d;%ls;%d\n",
                         single->getTitle().c_str(),
                         single->getAuthor().c_str(),
                         single->getYear(),
                         single->getGenre().c_str(),
                         single->getTotalDuration());
            } else {
                Album* album = (Album*)item;
                fwprintf(file, L"Альбом;%ls;%ls;%d;%d\n",
                         album->getTitle().c_str(),
                         album->getAuthor().c_str(),
                         album->getYear(),
                         album->getTrackCount());

                for (const Track& track : album->getTracks()) {
                    fwprintf(file, L"Трек;%ls;%d\n",
                             track.name.c_str(),
                             track.seconds);
                }
            }
        }

        fclose(file);
        return true;
    }

    bool loadFromFile(const wstring& fileName) {
        FILE* file = _wfopen(fileName.c_str(), L"r, ccs=UTF-8");
        if (!file) return false;

        clear();

        wchar_t line[4096];
        while (fgetws(line, 4096, file)) {
            wstring str = line;
            if (str.empty()) continue;

            if (str.find(L"Сингл") == 0) {
                size_t p1 = str.find(L';');
                size_t p2 = str.find(L';', p1 + 1);
                size_t p3 = str.find(L';', p2 + 1);
                size_t p4 = str.find(L';', p3 + 1);
                size_t p5 = str.find(L';', p4 + 1);

                if (p1 == wstring::npos || p2 == wstring::npos ||
                    p3 == wstring::npos || p4 == wstring::npos ||
                    p5 == wstring::npos) {
                    continue;
                }

                wstring title = str.substr(p1 + 1, p2 - p1 - 1);
                wstring author = str.substr(p2 + 1, p3 - p2 - 1);
                int year = _wtoi(str.substr(p3 + 1, p4 - p3 - 1).c_str());
                wstring genre = str.substr(p4 + 1, p5 - p4 - 1);
                int duration = _wtoi(str.substr(p5 + 1).c_str());

                add(new Single(title, author, year, genre, duration));
            } else if (str.find(L"Альбом") == 0) {
                size_t p1 = str.find(L';');
                size_t p2 = str.find(L';', p1 + 1);
                size_t p3 = str.find(L';', p2 + 1);
                size_t p4 = str.find(L';', p3 + 1);

                if (p1 == wstring::npos || p2 == wstring::npos ||
                    p3 == wstring::npos || p4 == wstring::npos) {
                    continue;
                }

                wstring title = str.substr(p1 + 1, p2 - p1 - 1);
                wstring author = str.substr(p2 + 1, p3 - p2 - 1);
                int year = _wtoi(str.substr(p3 + 1, p4 - p3 - 1).c_str());
                int trackCount = _wtoi(str.substr(p4 + 1).c_str());

                Album* album = new Album(title, author, year);
                for (int i = 0; i < trackCount && fgetws(line, 4096, file); ++i) {
                    wstring trackLine = line;
                    size_t tp1 = trackLine.find(L';');
                    size_t tp2 = trackLine.find(L';', tp1 + 1);

                    if (tp1 == wstring::npos || tp2 == wstring::npos) {
                        continue;
                    }

                    wstring trackName = trackLine.substr(tp1 + 1, tp2 - tp1 - 1);
                    int trackDuration = _wtoi(trackLine.substr(tp2 + 1).c_str());
                    album->addTrack(Track(trackName, trackDuration));
                }

                add(album);
            }
        }

        fclose(file);
        return true;
    }
};

MusicCollection collection;
HWND hList, hDetail, hEditTitle, hEditAuthor, hEditYear;
HWND hEditGenre, hEditDuration;
HWND hEditTrack, hEditTrackDuration, hTrackList, hBtnAddTrack;
HWND hRadioSingle, hRadioAlbum;
HWND hLabelGenre, hLabelDuration, hLabelTrack, hLabelTrackDuration;
bool isAlbum = false;
vector<Track> tempTracks;

void setLargeTextLimit(HWND hEdit) {
    SendMessage(hEdit, EM_LIMITTEXT, 10000, 0);
}

void refreshList() {
    SendMessage(hList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < collection.size(); ++i) {
        SendMessage(hList, LB_ADDSTRING, 0,
                    (LPARAM)collection.getItem(i)->getInfo().c_str());
    }
}

void showDetail(int index) {
    MusicItem* item = collection.getItem(index);
    SetWindowText(hDetail, item ? item->getFullInfo().c_str() : L"");
}

void clearInputFields() {
    SetWindowText(hEditTitle, L"");
    SetWindowText(hEditAuthor, L"");
    SetWindowText(hEditYear, L"");
    SetWindowText(hEditGenre, L"");
    SetWindowText(hEditDuration, L"");
    SetWindowText(hEditTrack, L"");
    SetWindowText(hEditTrackDuration, L"");
    SendMessage(hTrackList, LB_RESETCONTENT, 0, 0);
}

void addTrack() {
    wstring name = getWindowTextDynamic(hEditTrack);
    wstring durationText = getWindowTextDynamic(hEditTrackDuration);
    int seconds = _wtoi(durationText.c_str());

    if (name.empty()) {
        MessageBox(GetParent(hEditTrack), L"Введите название трека", L"Ошибка", MB_OK);
        return;
    }

    if (seconds <= 0) {
        MessageBox(GetParent(hEditTrack), L"Введите корректную длительность трека", L"Ошибка", MB_OK);
        return;
    }

    tempTracks.push_back(Track(name, seconds));

    wstring text = to_wstring(tempTracks.size()) + L") " + name +
                   L" (" + formatDuration(seconds) + L")";
    SendMessage(hTrackList, LB_ADDSTRING, 0, (LPARAM)text.c_str());

    SetWindowText(hEditTrack, L"");
    SetWindowText(hEditTrackDuration, L"");
}

void addItem() {
    wstring title = getWindowTextDynamic(hEditTitle);
    wstring author = getWindowTextDynamic(hEditAuthor);
    wstring yearText = getWindowTextDynamic(hEditYear);
    int year = _wtoi(yearText.c_str());

    if (title.empty() || author.empty() || year <= 0) {
        MessageBox(GetParent(hEditTitle), L"Заполните название, автора и год", L"Ошибка", MB_OK);
        return;
    }

    if (!isAlbum) {
        wstring genre = getWindowTextDynamic(hEditGenre);
        wstring durationText = getWindowTextDynamic(hEditDuration);
        int duration = _wtoi(durationText.c_str());

        if (genre.empty() || duration <= 0) {
            MessageBox(GetParent(hEditTitle), L"Заполните жанр и длительность", L"Ошибка", MB_OK);
            return;
        }

        collection.add(new Single(title, author, year, genre, duration));
    } else {
        if (tempTracks.empty()) {
            MessageBox(GetParent(hEditTitle), L"Добавьте хотя бы один трек", L"Ошибка", MB_OK);
            return;
        }

        Album* album = new Album(title, author, year);
        for (const Track& track : tempTracks) {
            album->addTrack(track);
        }

        collection.add(album);
        tempTracks.clear();
    }

    refreshList();
    clearInputFields();
}

void removeItem() {
    int selected = (int)SendMessage(hList, LB_GETCURSEL, 0, 0);
    if (selected == LB_ERR) {
        MessageBox(GetParent(hList), L"Выберите произведение", L"Ошибка", MB_OK);
        return;
    }

    collection.remove(selected);
    refreshList();
    showDetail(-1);
}

void saveToFile() {
    OPENFILENAME ofn = {0};
    wchar_t path[MAX_PATH] = L"collection.txt";

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetParent(hList);
    ofn.lpstrFilter = L"Текстовые файлы\0*.txt\0Все файлы\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (!GetSaveFileName(&ofn)) return;

    if (collection.saveToFile(path)) {
        MessageBox(GetParent(hList), L"Сохранено", L"Файл", MB_OK);
    } else {
        MessageBox(GetParent(hList), L"Ошибка сохранения", L"Ошибка", MB_OK);
    }
}

void loadFromFile() {
    OPENFILENAME ofn = {0};
    wchar_t path[MAX_PATH] = L"";

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetParent(hList);
    ofn.lpstrFilter = L"Текстовые файлы\0*.txt\0Все файлы\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST;

    if (!GetOpenFileName(&ofn)) return;

    if (collection.loadFromFile(path)) {
        refreshList();
        showDetail(-1);
        MessageBox(GetParent(hList), L"Загружено", L"Файл", MB_OK);
    } else {
        MessageBox(GetParent(hList), L"Ошибка загрузки", L"Ошибка", MB_OK);
    }
}

void showStats() {
    int singles, albums, totalSeconds;
    collection.getStats(singles, albums, totalSeconds);

    wstring message = L"Всего произведений: " + to_wstring(collection.size()) + L"\n";
    message += L"Синглов: " + to_wstring(singles) + L"\n";
    message += L"Альбомов: " + to_wstring(albums) + L"\n";
    message += L"Общая длительность: " + formatDuration(totalSeconds);

    MessageBox(GetParent(hList), message.c_str(), L"Статистика", MB_OK);
}

void showSearchResults(const vector<int>& results) {
    if (results.empty()) {
        MessageBox(GetParent(hList), L"Ничего не найдено", L"Поиск", MB_OK);
        return;
    }

    wstring message;
    for (int index : results) {
        message += collection.getItem(index)->getInfo() + L"\r\n";
    }

    MessageBox(GetParent(hList), message.c_str(), L"Результаты поиска", MB_OK);
}

void findByAuthor() {
    wstring author = getWindowTextDynamic(hEditAuthor);
    if (author.empty()) {
        MessageBox(GetParent(hList), L"Введите автора в поле ввода", L"Поиск", MB_OK);
        return;
    }

    showSearchResults(collection.findByAuthor(author));
}

void findByTitle() {
    wstring title = getWindowTextDynamic(hEditTitle);
    if (title.empty()) {
        MessageBox(GetParent(hList), L"Введите название в поле ввода", L"Поиск", MB_OK);
        return;
    }

    showSearchResults(collection.findByTitle(title));
}

void updateUI() {
    if (isAlbum) {
        ShowWindow(hLabelGenre, SW_HIDE);
        ShowWindow(hEditGenre, SW_HIDE);
        ShowWindow(hLabelDuration, SW_HIDE);
        ShowWindow(hEditDuration, SW_HIDE);

        ShowWindow(hLabelTrack, SW_SHOW);
        ShowWindow(hEditTrack, SW_SHOW);
        ShowWindow(hLabelTrackDuration, SW_SHOW);
        ShowWindow(hEditTrackDuration, SW_SHOW);
        ShowWindow(hBtnAddTrack, SW_SHOW);
        ShowWindow(hTrackList, SW_SHOW);
    } else {
        ShowWindow(hLabelGenre, SW_SHOW);
        ShowWindow(hEditGenre, SW_SHOW);
        ShowWindow(hLabelDuration, SW_SHOW);
        ShowWindow(hEditDuration, SW_SHOW);

        ShowWindow(hLabelTrack, SW_HIDE);
        ShowWindow(hEditTrack, SW_HIDE);
        ShowWindow(hLabelTrackDuration, SW_HIDE);
        ShowWindow(hEditTrackDuration, SW_HIDE);
        ShowWindow(hBtnAddTrack, SW_HIDE);
        ShowWindow(hTrackList, SW_HIDE);

        tempTracks.clear();
        SendMessage(hTrackList, LB_RESETCONTENT, 0, 0);
    }
}

LRESULT CALLBACK WindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        CreateWindow(L"STATIC", L"Добавление произведения:", WS_CHILD | WS_VISIBLE,
                     10, 10, 200, 20, hWnd, NULL, NULL, NULL);

        hRadioSingle = CreateWindow(L"BUTTON", L"Сингл",
                                    WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
                                    10, 35, 80, 25, hWnd, (HMENU)1, NULL, NULL);
        hRadioAlbum = CreateWindow(L"BUTTON", L"Альбом",
                                   WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
                                   100, 35, 90, 25, hWnd, (HMENU)2, NULL, NULL);

        CreateWindow(L"STATIC", L"Название:", WS_CHILD | WS_VISIBLE,
                     10, 70, 75, 20, hWnd, NULL, NULL, NULL);
        hEditTitle = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                  95, 68, 650, 22, hWnd, NULL, NULL, NULL);

        CreateWindow(L"STATIC", L"Автор:", WS_CHILD | WS_VISIBLE,
                     10, 98, 75, 20, hWnd, NULL, NULL, NULL);
        hEditAuthor = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                   95, 96, 650, 22, hWnd, NULL, NULL, NULL);

        CreateWindow(L"STATIC", L"Год:", WS_CHILD | WS_VISIBLE,
                     10, 126, 75, 20, hWnd, NULL, NULL, NULL);
        hEditYear = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                                 95, 124, 100, 22, hWnd, NULL, NULL, NULL);

        hLabelGenre = CreateWindow(L"STATIC", L"Жанр:", WS_CHILD | WS_VISIBLE,
                                   10, 154, 75, 20, hWnd, NULL, NULL, NULL);
        hEditGenre = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                  95, 152, 300, 22, hWnd, NULL, NULL, NULL);

        hLabelDuration = CreateWindow(L"STATIC", L"Секунд:", WS_CHILD | WS_VISIBLE,
                                      410, 154, 65, 20, hWnd, NULL, NULL, NULL);
        hEditDuration = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                                     480, 152, 100, 22, hWnd, NULL, NULL, NULL);

        hLabelTrack = CreateWindow(L"STATIC", L"Трек:", WS_CHILD | WS_VISIBLE,
                                   10, 154, 75, 20, hWnd, NULL, NULL, NULL);
        hEditTrack = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                  95, 152, 425, 22, hWnd, NULL, NULL, NULL);

        hLabelTrackDuration = CreateWindow(L"STATIC", L"Секунд:", WS_CHILD | WS_VISIBLE,
                                           530, 154, 65, 20, hWnd, NULL, NULL, NULL);
        hEditTrackDuration = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                                          600, 152, 80, 22, hWnd, NULL, NULL, NULL);

        hBtnAddTrack = CreateWindow(L"BUTTON", L"+", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    690, 152, 35, 22, hWnd, (HMENU)100, NULL, NULL);
        hTrackList = CreateWindow(L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL,
                                  95, 182, 650, 70, hWnd, NULL, NULL, NULL);

        CreateWindow(L"BUTTON", L"Добавить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     95, 270, 105, 30, hWnd, (HMENU)200, NULL, NULL);
        CreateWindow(L"BUTTON", L"Удалить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     210, 270, 105, 30, hWnd, (HMENU)201, NULL, NULL);
        CreateWindow(L"BUTTON", L"Поиск автору", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     325, 270, 115, 30, hWnd, (HMENU)202, NULL, NULL);
        CreateWindow(L"BUTTON", L"Поиск назв.", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     450, 270, 115, 30, hWnd, (HMENU)203, NULL, NULL);
        CreateWindow(L"BUTTON", L"Сорт. году", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     575, 270, 105, 30, hWnd, (HMENU)204, NULL, NULL);
        CreateWindow(L"BUTTON", L"Сорт. длит.", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     690, 270, 105, 30, hWnd, (HMENU)205, NULL, NULL);

        CreateWindow(L"BUTTON", L"Статистика", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     95, 310, 105, 30, hWnd, (HMENU)206, NULL, NULL);
        CreateWindow(L"BUTTON", L"Сохранить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     210, 310, 105, 30, hWnd, (HMENU)207, NULL, NULL);
        CreateWindow(L"BUTTON", L"Загрузить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                     325, 310, 105, 30, hWnd, (HMENU)208, NULL, NULL);

        hList = CreateWindow(L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_BORDER |
                             WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY,
                             10, 360, 780, 150, hWnd, (HMENU)300, NULL, NULL);
        hDetail = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER |
                               ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                               10, 520, 780, 125, hWnd, NULL, NULL, NULL);

        setLargeTextLimit(hEditTitle);
        setLargeTextLimit(hEditAuthor);
        setLargeTextLimit(hEditGenre);
        setLargeTextLimit(hEditTrack);

        SendMessage(hRadioSingle, BM_SETCHECK, BST_CHECKED, 0);
        isAlbum = false;
        updateUI();
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1:
            isAlbum = false;
            updateUI();
            break;
        case 2:
            isAlbum = true;
            updateUI();
            break;
        case 100:
            addTrack();
            break;
        case 200:
            addItem();
            break;
        case 201:
            removeItem();
            break;
        case 202:
            findByAuthor();
            break;
        case 203:
            findByTitle();
            break;
        case 204:
            collection.sortByYear();
            refreshList();
            break;
        case 205:
            collection.sortByDuration();
            refreshList();
            break;
        case 206:
            showStats();
            break;
        case 207:
            saveToFile();
            break;
        case 208:
            loadFromFile();
            break;
        case 300:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                int selected = (int)SendMessage(hList, LB_GETCURSEL, 0, 0);
                showDetail(selected);
            }
            break;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX ic = { sizeof(ic), ICC_WIN95_CLASSES };
    InitCommonControlsEx(&ic);

    WNDCLASS wc = {0};
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpfnWndProc = WindowProc;
    wc.lpszClassName = L"PhonotekaApp";

    if (!RegisterClass(&wc)) {
        return 1;
    }

    HWND hWnd = CreateWindowEx(0, L"PhonotekaApp",
                               L"Фонотека - коллекция музыкальных произведений",
                               WS_OVERLAPPEDWINDOW,
                               CW_USEDEFAULT, CW_USEDEFAULT,
                               830, 710,
                               NULL, NULL, hInstance, NULL);

    if (!hWnd) {
        return 1;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
