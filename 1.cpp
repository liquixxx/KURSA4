#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")

using namespace std;

wstring formatDuration(int sec) {
    int min = sec / 60;
    int s = sec % 60;
    wstring result = to_wstring(min) + L":";
    if (s < 10) result += L"0";
    result += to_wstring(s);
    return result;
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
    MusicItem(wstring t, wstring a, int y) : title(t), author(a), year(y) {}
    virtual ~MusicItem() {}
    wstring getTitle() const { return title; }
    wstring getAuthor() const { return author; }
    int getYear() const { return year; }
    virtual int getTotalDuration() const { return 0; }
    virtual wstring getType() const = 0;
    virtual wstring getInfo() const = 0;
    virtual wstring getFullInfo() const = 0;
};

class Single : public MusicItem {
private:
    wstring genre;
    int duration;
public:
    Single(wstring t, wstring a, int y, wstring g, int d)
        : MusicItem(t, a, y), genre(g), duration(d) {}
    int getTotalDuration() const override { return duration; }
    wstring getType() const override { return L"Сингл"; }
    wstring getGenre() const { return genre; }
    wstring getInfo() const override {
        return L"[" + getType() + L"] " + title + L" | " + author + L" | " +
               to_wstring(year) + L" | " + formatDuration(duration) + L" | " + genre;
    }
    wstring getFullInfo() const override {
        return L"Тип: Сингл\r\nНазвание: " + title + L"\r\nАвтор: " + author +
               L"\r\nГод: " + to_wstring(year) + L"\r\nЖанр: " + genre +
               L"\r\nДлительность: " + formatDuration(duration);
    }
};

class Album : public MusicItem {
private:
    vector<Track> tracks;
public:
    Album(wstring t, wstring a, int y) : MusicItem(t, a, y) {}
    void addTrack(const Track& tr) { tracks.push_back(tr); }
    int getTrackCount() const { return (int)tracks.size(); }
    int getTotalDuration() const override {
        int sum = 0;
        for (size_t i = 0; i < tracks.size(); i++)
            sum += tracks[i].seconds;
        return sum;
    }
    wstring getType() const override { return L"Альбом"; }
    wstring getInfo() const override {
        return L"[" + getType() + L"] " + title + L" | " + author + L" | " +
               to_wstring(year) + L" | " + formatDuration(getTotalDuration()) +
               L" (" + to_wstring(tracks.size()) + L" тр.)";
    }
    wstring getFullInfo() const override {
        wstring info = L"Тип: Альбом\r\nНазвание: " + title + L"\r\nАвтор: " + author +
                       L"\r\nГод: " + to_wstring(year) + L"\r\nДлительность: " +
                       formatDuration(getTotalDuration()) + L"\r\nТреки:\r\n";
        for (size_t i = 0; i < tracks.size(); i++) {
            info += L"  " + to_wstring(i+1) + L". " + tracks[i].name +
                    L" (" + formatDuration(tracks[i].seconds) + L")\r\n";
        }
        return info;
    }
    const vector<Track>& getTracks() const { return tracks; }
};

class MusicCollection {
private:
    vector<MusicItem*> items;

public:
    ~MusicCollection() {
        for (MusicItem* it : items) delete it;
    }

    void add(MusicItem* it) {
        items.push_back(it);
    }

    int size() const {
        return (int)items.size();
    }

    MusicItem* getItem(int index) const {
        if (index >= 0 && index < (int)items.size())
            return items[index];
        return nullptr;
    }

    void remove(int index) {
        if (index < 0 || index >= (int)items.size()) return;
        delete items[index];
        items.erase(items.begin() + index);
    }

    void clear() {
        for (MusicItem* it : items) delete it;
        items.clear();
    }

    void sortByYear() {
        for (size_t i = 0; i < items.size() - 1; i++) {
            for (size_t j = 0; j < items.size() - i - 1; j++) {
                if (items[j]->getYear() > items[j+1]->getYear()) {
                    swap(items[j], items[j+1]);
                }
            }
        }
    }

    void sortByDuration() {
        for (size_t i = 0; i < items.size() - 1; i++) {
            for (size_t j = 0; j < items.size() - i - 1; j++) {
                if (items[j]->getTotalDuration() > items[j+1]->getTotalDuration()) {
                    swap(items[j], items[j+1]);
                }
            }
        }
    }

    vector<int> findByAuthor(const wstring& author) const {
        vector<int> result;
        for (size_t i = 0; i < items.size(); i++) {
            if (items[i]->getAuthor() == author) {
                result.push_back((int)i);
            }
        }
        return result;
    }

    vector<int> findByTitle(const wstring& title) const {
        vector<int> result;
        for (size_t i = 0; i < items.size(); i++) {
            if (items[i]->getTitle() == title) {
                result.push_back((int)i);
            }
        }
        return result;
    }

    void getStats(int& singles, int& albums, int& totalSec) const {
        singles = 0;
        albums = 0;
        totalSec = 0;
        for (size_t i = 0; i < items.size(); i++) {
            totalSec += items[i]->getTotalDuration();
            if (items[i]->getType() == L"Сингл") singles++;
            else albums++;
        }
    }

    bool saveToFile(const wstring& filename) const {
        FILE* f = _wfopen(filename.c_str(), L"w, ccs=UTF-8");
        if (!f) return false;

        for (size_t i = 0; i < items.size(); i++) {
            if (items[i]->getType() == L"Сингл") {
                Single* s = (Single*)items[i];
                fwprintf(f, L"Сингл;%ls;%ls;%d;%ls;%d\n",
                    s->getTitle().c_str(), s->getAuthor().c_str(),
                    s->getYear(), s->getGenre().c_str(), s->getTotalDuration());
            } else {
                Album* a = (Album*)items[i];
                fwprintf(f, L"Альбом;%ls;%ls;%d;%d\n",
                    a->getTitle().c_str(), a->getAuthor().c_str(),
                    a->getYear(), a->getTrackCount());
                for (size_t j = 0; j < a->getTracks().size(); j++) {
                    fwprintf(f, L"Трек;%ls;%d\n",
                        a->getTracks()[j].name.c_str(),
                        a->getTracks()[j].seconds);
                }
            }
        }
        fclose(f);
        return true;
    }

    bool loadFromFile(const wstring& filename) {
        FILE* f = _wfopen(filename.c_str(), L"r, ccs=UTF-8");
        if (!f) return false;

        clear();

        wchar_t line[1000];
        while (fgetws(line, 1000, f)) {
            wstring str = line;
            if (str.empty()) continue;

            if (str.find(L"Сингл") == 0) {
                int p1 = (int)str.find(L';');
                int p2 = (int)str.find(L';', p1+1);
                int p3 = (int)str.find(L';', p2+1);
                int p4 = (int)str.find(L';', p3+1);
                int p5 = (int)str.find(L';', p4+1);

                wstring title = str.substr(p1+1, p2-p1-1);
                wstring author = str.substr(p2+1, p3-p2-1);
                int year = _wtoi(str.substr(p3+1, p4-p3-1).c_str());
                wstring genre = str.substr(p4+1, p5-p4-1);
                int duration = _wtoi(str.substr(p5+1).c_str());

                add(new Single(title, author, year, genre, duration));
            }
            else if (str.find(L"Альбом") == 0) {
                int p1 = (int)str.find(L';');
                int p2 = (int)str.find(L';', p1+1);
                int p3 = (int)str.find(L';', p2+1);
                int p4 = (int)str.find(L';', p3+1);

                wstring title = str.substr(p1+1, p2-p1-1);
                wstring author = str.substr(p2+1, p3-p2-1);
                int year = _wtoi(str.substr(p3+1, p4-p3-1).c_str());
                int trackCount = _wtoi(str.substr(p4+1).c_str());

                Album* album = new Album(title, author, year);
                for (int i = 0; i < trackCount; i++) {
                    fgetws(line, 1000, f);
                    wstring trackLine = line;
                    int tp1 = (int)trackLine.find(L';');
                    int tp2 = (int)trackLine.find(L';', tp1+1);

                    wstring trackName = trackLine.substr(tp1+1, tp2-tp1-1);
                    int trackDur = _wtoi(trackLine.substr(tp2+1).c_str());
                    album->addTrack(Track(trackName, trackDur));
                }
                add(album);
            }
        }
        fclose(f);
        return true;
    }
};

MusicCollection collection;
HWND hList, hDetail, hEditTitle, hEditAuthor, hEditYear;
HWND hEditGenre, hEditDur;
HWND hEditTrack, hEditTrackDur, hTrackList, hBtnAddTrack;
HWND hRadioSingle, hRadioAlbum;
HWND hLabelGenre, hLabelDur, hLabelTrack, hLabelTrackDur;
bool isAlbum = false;
vector<Track> tempTracks;

void refreshList() {
    SendMessage(hList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < collection.size(); i++) {
        SendMessage(hList, LB_ADDSTRING, 0, (LPARAM)collection.getItem(i)->getInfo().c_str());
    }
}

void showDetail(int index) {
    if (index < 0 || index >= collection.size()) {
        SetWindowText(hDetail, L"");
        return;
    }
    SetWindowText(hDetail, collection.getItem(index)->getFullInfo().c_str());
}

void addTrack() {
    int len = GetWindowTextLengthW(hEditTrack);
    if (len == 0) {
        MessageBox(GetParent(hEditTrack), L"Введите название трека", L"Ошибка", MB_OK);
        return;
    }
    
    wchar_t* buf = new wchar_t[len + 1];
    GetWindowTextW(hEditTrack, buf, len + 1);
    wstring name = buf;
    delete[] buf;
    
    wchar_t durBuf[256];
    GetWindowText(hEditTrackDur, durBuf, 256);
    int sec = _wtoi(durBuf);
    
    if (sec <= 0) {
        MessageBox(GetParent(hEditTrack), L"Введите корректную длительность трека", L"Ошибка", MB_OK);
        return;
    }
    
    tempTracks.push_back(Track(name, sec));
    wstring trackText = to_wstring(tempTracks.size()) + L") " + name + L" (" + formatDuration(sec) + L")";
    SendMessage(hTrackList, LB_ADDSTRING, 0, (LPARAM)trackText.c_str());
    SetWindowText(hEditTrack, L"");
    SetWindowText(hEditTrackDur, L"");
}

void addItem() {
    int lenTitle = GetWindowTextLengthW(hEditTitle);
    int lenAuthor = GetWindowTextLengthW(hEditAuthor);
    
    if (lenTitle == 0 || lenAuthor == 0) {
        MessageBox(GetParent(hEditTitle), L"Заполните название и автора", L"Ошибка", MB_OK);
        return;
    }
    
    wchar_t* bufTitle = new wchar_t[lenTitle + 1];
    wchar_t* bufAuthor = new wchar_t[lenAuthor + 1];
    
    GetWindowTextW(hEditTitle, bufTitle, lenTitle + 1);
    GetWindowTextW(hEditAuthor, bufAuthor, lenAuthor + 1);
    
    wstring title = bufTitle;
    wstring author = bufAuthor;
    
    delete[] bufTitle;
    delete[] bufAuthor;
    
    wchar_t yearBuf[256];
    GetWindowText(hEditYear, yearBuf, 256);
    int year = _wtoi(yearBuf);
    
    if (year <= 0) {
        MessageBox(GetParent(hEditTitle), L"Заполните год", L"Ошибка", MB_OK);
        return;
    }
    
    if (!isAlbum) {
        int lenGenre = GetWindowTextLengthW(hEditGenre);
        if (lenGenre == 0) {
            MessageBox(GetParent(hEditTitle), L"Заполните жанр", L"Ошибка", MB_OK);
            return;
        }
        
        wchar_t* bufGenre = new wchar_t[lenGenre + 1];
        GetWindowTextW(hEditGenre, bufGenre, lenGenre + 1);
        wstring genre = bufGenre;
        delete[] bufGenre;
        
        wchar_t durBuf[256];
        GetWindowText(hEditDur, durBuf, 256);
        int dur = _wtoi(durBuf);
        
        if (dur <= 0) {
            MessageBox(GetParent(hEditTitle), L"Заполните длительность", L"Ошибка", MB_OK);
            return;
        }
        collection.add(new Single(title, author, year, genre, dur));
    } else {
        if (tempTracks.empty()) {
            MessageBox(GetParent(hEditTitle), L"Добавьте хотя бы один трек", L"Ошибка", MB_OK);
            return;
        }
        
        Album* album = new Album(title, author, year);
        for (size_t i = 0; i < tempTracks.size(); i++) {
            album->addTrack(tempTracks[i]);
        }
        collection.add(album);
        tempTracks.clear();
    }
    
    refreshList();
    
    SetWindowText(hEditTitle, L"");
    SetWindowText(hEditAuthor, L"");
    SetWindowText(hEditYear, L"");
    SetWindowText(hEditGenre, L"");
    SetWindowText(hEditDur, L"");
    SetWindowText(hEditTrack, L"");
    SetWindowText(hEditTrackDur, L"");
    SendMessage(hTrackList, LB_RESETCONTENT, 0, 0);
}

void removeItem() {
    int sel = (int)SendMessage(hList, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR) {
        MessageBox(GetParent(hList), L"Выберите произведение", L"", MB_OK);
        return;
    }
    collection.remove(sel);
    refreshList();
    showDetail(-1);
}

void saveToFile() {
    OPENFILENAME ofn = {0};
    wchar_t path[MAX_PATH] = L"collection.txt";
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetParent(hList);
    ofn.lpstrFilter = L"Text Files\0*.txt\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT;
    
    if (!GetSaveFileName(&ofn)) return;
    
    if (collection.saveToFile(path)) {
        MessageBox(GetParent(hList), L"Сохранено!", L"", MB_OK);
    } else {
        MessageBox(GetParent(hList), L"Ошибка сохранения", L"Ошибка", MB_OK);
    }
}

void loadFromFile() {
    OPENFILENAME ofn = {0};
    wchar_t path[MAX_PATH] = L"";
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetParent(hList);
    ofn.lpstrFilter = L"Text Files\0*.txt\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST;
    
    if (!GetOpenFileName(&ofn)) return;
    
    if (collection.loadFromFile(path)) {
        refreshList();
        MessageBox(GetParent(hList), L"Загружено!", L"", MB_OK);
    } else {
        MessageBox(GetParent(hList), L"Ошибка загрузки", L"Ошибка", MB_OK);
    }
}

void showStats() {
    if (collection.size() == 0) {
        MessageBox(GetParent(hList), L"Коллекция пуста", L"Статистика", MB_OK);
        return;
    }
    
    int singles, albums, totalSec;
    collection.getStats(singles, albums, totalSec);
    
    wstring msg = L"Всего произведений: " + to_wstring(collection.size()) + L"\n";
    msg += L"Синглов: " + to_wstring(singles) + L"\n";
    msg += L"Альбомов: " + to_wstring(albums) + L"\n";
    msg += L"Общая длительность: " + to_wstring(totalSec / 60) + L" мин " + to_wstring(totalSec % 60) + L" сек";
    
    MessageBox(GetParent(hList), msg.c_str(), L"Статистика", MB_OK);
}

void findByAuthor() {
    int len = GetWindowTextLengthW(hEditAuthor);
    if (len == 0) {
        MessageBox(GetParent(hList), L"Введите автора в поле ввода", L"Поиск", MB_OK);
        return;
    }
    
    wchar_t* buf = new wchar_t[len + 1];
    GetWindowTextW(hEditAuthor, buf, len + 1);
    wstring author = buf;
    delete[] buf;
    
    vector<int> results = collection.findByAuthor(author);
    if (results.empty()) {
        MessageBox(GetParent(hList), L"Ничего не найдено", L"Результаты поиска", MB_OK);
    } else {
        wstring msg;
        for (size_t i = 0; i < results.size(); i++) {
            msg += collection.getItem(results[i])->getInfo() + L"\r\n";
        }
        MessageBox(GetParent(hList), msg.c_str(), L"Результаты поиска", MB_OK);
    }
}

void findByTitle() {
    int len = GetWindowTextLengthW(hEditTitle);
    if (len == 0) {
        MessageBox(GetParent(hList), L"Введите название в поле ввода", L"Поиск", MB_OK);
        return;
    }
    
    wchar_t* buf = new wchar_t[len + 1];
    GetWindowTextW(hEditTitle, buf, len + 1);
    wstring title = buf;
    delete[] buf;
    
    vector<int> results = collection.findByTitle(title);
    if (results.empty()) {
        MessageBox(GetParent(hList), L"Ничего не найдено", L"Результаты поиска", MB_OK);
    } else {
        wstring msg;
        for (size_t i = 0; i < results.size(); i++) {
            msg += collection.getItem(results[i])->getInfo() + L"\r\n";
        }
        MessageBox(GetParent(hList), msg.c_str(), L"Результаты поиска", MB_OK);
    }
}

void updateUI() {
    if (isAlbum) {
        ShowWindow(hLabelGenre, SW_HIDE);
        ShowWindow(hEditGenre, SW_HIDE);
        ShowWindow(hLabelDur, SW_HIDE);
        ShowWindow(hEditDur, SW_HIDE);
        ShowWindow(hLabelTrack, SW_SHOW);
        ShowWindow(hEditTrack, SW_SHOW);
        ShowWindow(hLabelTrackDur, SW_SHOW);
        ShowWindow(hEditTrackDur, SW_SHOW);
        ShowWindow(hBtnAddTrack, SW_SHOW);
        ShowWindow(hTrackList, SW_SHOW);
    } else {
        ShowWindow(hLabelGenre, SW_SHOW);
        ShowWindow(hEditGenre, SW_SHOW);
        ShowWindow(hLabelDur, SW_SHOW);
        ShowWindow(hEditDur, SW_SHOW);
        ShowWindow(hLabelTrack, SW_HIDE);
        ShowWindow(hEditTrack, SW_HIDE);
        ShowWindow(hLabelTrackDur, SW_HIDE);
        ShowWindow(hEditTrackDur, SW_HIDE);
        ShowWindow(hBtnAddTrack, SW_HIDE);
        ShowWindow(hTrackList, SW_HIDE);
        tempTracks.clear();
        SendMessage(hTrackList, LB_RESETCONTENT, 0, 0);
    }
}

LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        CreateWindow(L"STATIC", L"Добавление произведения:", WS_CHILD | WS_VISIBLE, 10, 10, 200, 20, hWnd, NULL, NULL, NULL);
        
        hRadioSingle = CreateWindow(L"BUTTON", L"Сингл", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, 10, 35, 70, 25, hWnd, (HMENU)1, NULL, NULL);
        hRadioAlbum = CreateWindow(L"BUTTON", L"Альбом", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 90, 35, 70, 25, hWnd, (HMENU)2, NULL, NULL);
        
        CreateWindow(L"STATIC", L"Название:", WS_CHILD | WS_VISIBLE, 10, 70, 70, 20, hWnd, NULL, NULL, NULL);
        hEditTitle = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 90, 68, 300, 22, hWnd, NULL, NULL, NULL);
        
        CreateWindow(L"STATIC", L"Автор:", WS_CHILD | WS_VISIBLE, 10, 97, 70, 20, hWnd, NULL, NULL, NULL);
        hEditAuthor = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 90, 95, 300, 22, hWnd, NULL, NULL, NULL);
        
        CreateWindow(L"STATIC", L"Год:", WS_CHILD | WS_VISIBLE, 10, 124, 70, 20, hWnd, NULL, NULL, NULL);
        hEditYear = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 90, 122, 100, 22, hWnd, NULL, NULL, NULL);
        
        hLabelGenre = CreateWindow(L"STATIC", L"Жанр:", WS_CHILD | WS_VISIBLE, 10, 151, 70, 20, hWnd, NULL, NULL, NULL);
        hEditGenre = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 90, 149, 300, 22, hWnd, NULL, NULL, NULL);
        
        hLabelDur = CreateWindow(L"STATIC", L"Секунд:", WS_CHILD | WS_VISIBLE, 10, 178, 70, 20, hWnd, NULL, NULL, NULL);
        hEditDur = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 90, 176, 100, 22, hWnd, NULL, NULL, NULL);
        
        hLabelTrack = CreateWindow(L"STATIC", L"Трек:", WS_CHILD | WS_VISIBLE, 10, 151, 70, 20, hWnd, NULL, NULL, NULL);
        hEditTrack = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 90, 149, 450, 22, hWnd, NULL, NULL, NULL);
        
        hLabelTrackDur = CreateWindow(L"STATIC", L"Секунд:", WS_CHILD | WS_VISIBLE, 550, 151, 60, 20, hWnd, NULL, NULL, NULL);
        hEditTrackDur = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 620, 149, 80, 22, hWnd, NULL, NULL, NULL);
        
        hBtnAddTrack = CreateWindow(L"BUTTON", L"+", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 710, 149, 30, 22, hWnd, (HMENU)100, NULL, NULL);
        hTrackList = CreateWindow(L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL, 90, 176, 650, 70, hWnd, NULL, NULL, NULL);
        
        CreateWindow(L"BUTTON", L"Добавить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 90, 260, 100, 30, hWnd, (HMENU)200, NULL, NULL);
        CreateWindow(L"BUTTON", L"Удалить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 200, 260, 100, 30, hWnd, (HMENU)201, NULL, NULL);
        CreateWindow(L"BUTTON", L"Поиск автору", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 310, 260, 100, 30, hWnd, (HMENU)202, NULL, NULL);
        
        CreateWindow(L"BUTTON", L"Поиск назв.", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 420, 260, 100, 30, hWnd, (HMENU)203, NULL, NULL);
        CreateWindow(L"BUTTON", L"Сорт. году", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 530, 260, 100, 30, hWnd, (HMENU)204, NULL, NULL);
        CreateWindow(L"BUTTON", L"Сорт. длит.", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 640, 260, 100, 30, hWnd, (HMENU)205, NULL, NULL);
        
        CreateWindow(L"BUTTON", L"Статистика", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 90, 300, 100, 30, hWnd, (HMENU)206, NULL, NULL);
        CreateWindow(L"BUTTON", L"Сохранить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 200, 300, 100, 30, hWnd, (HMENU)207, NULL, NULL);
        CreateWindow(L"BUTTON", L"Загрузить", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 310, 300, 100, 30, hWnd, (HMENU)208, NULL, NULL);
        
        hList = CreateWindow(L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY, 10, 350, 760, 140, hWnd, (HMENU)300, NULL, NULL);
        hDetail = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 10, 500, 760, 120, hWnd, NULL, NULL, NULL);
        
        SendMessage(hRadioSingle, BM_SETCHECK, BST_CHECKED, 0);
        isAlbum = false;
        updateUI();
        break;
        
    case WM_COMMAND:
        if (LOWORD(wParam) == 1) { isAlbum = false; updateUI(); }
        if (LOWORD(wParam) == 2) { isAlbum = true; updateUI(); }
        if (LOWORD(wParam) == 100) addTrack();
        if (LOWORD(wParam) == 200) addItem();
        if (LOWORD(wParam) == 201) removeItem();
        if (LOWORD(wParam) == 202) findByAuthor();
        if (LOWORD(wParam) == 203) findByTitle();
        if (LOWORD(wParam) == 204) { collection.sortByYear(); refreshList(); }
        if (LOWORD(wParam) == 205) { collection.sortByDuration(); refreshList(); }
        if (LOWORD(wParam) == 206) showStats();
        if (LOWORD(wParam) == 207) saveToFile();
        if (LOWORD(wParam) == 208) loadFromFile();
        if (LOWORD(wParam) == 300 && HIWORD(wParam) == LBN_SELCHANGE) {
            showDetail((int)SendMessage(hList, LB_GETCURSEL, 0, 0));
        }
        break;
        
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }
    
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmd) {
    INITCOMMONCONTROLSEX ic = {sizeof(ic), ICC_WIN95_CLASSES};
    InitCommonControlsEx(&ic);
    
    WNDCLASS wc = {0};
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpfnWndProc = WindowProc;
    wc.lpszClassName = L"PhonotekaApp";
    RegisterClass(&wc);
    
    HWND hWnd = CreateWindowEx(0, L"PhonotekaApp", L"Фонотека - Коллекция музыкальных произведений",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 800, 680, NULL, NULL, hInst, NULL);
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return (int)msg.wParam;
}
