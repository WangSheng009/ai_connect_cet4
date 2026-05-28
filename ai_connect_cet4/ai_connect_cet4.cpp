#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <windows.h>
#include <winhttp.h>
#include "json.hpp"
#pragma comment(lib, "winhttp.lib")
using namespace std;
using json = nlohmann::json;

const string API_KEY = "ark-922f950f-4067-4546-8f0c-45d18229139c-07764";

string httpPost(const string& host, const string& path, const string& jsonData)
{
    string res;
    DWORD dwSize = 0;
    DWORD dwDownloaded = 0;
    LPSTR pszOutBuffer;

    HINTERNET hSession = WinHttpOpen(L"WordAI", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
    HINTERNET hConnect = WinHttpConnect(hSession, L"ark.cn-beijing.volces.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", L"/api/v3/chat/completions", NULL, NULL, NULL, WINHTTP_FLAG_SECURE);

    wstring auth = L"Authorization: Bearer " + wstring(API_KEY.begin(), API_KEY.end());
    wstring contentType = L"Content-Type: application/json";

    WinHttpAddRequestHeaders(hRequest, auth.c_str(), -1, WINHTTP_ADDREQ_FLAG_ADD);
    WinHttpAddRequestHeaders(hRequest, contentType.c_str(), -1, WINHTTP_ADDREQ_FLAG_ADD);

    WinHttpSendRequest(hRequest, NULL, 0, (LPVOID)jsonData.c_str(), (DWORD)jsonData.size(), (DWORD)jsonData.size(), 0);
    WinHttpReceiveResponse(hRequest, NULL);

    do {
        WinHttpQueryDataAvailable(hRequest, &dwSize);
        if (dwSize == 0) break;
        pszOutBuffer = new char[dwSize + 1];
        ZeroMemory(pszOutBuffer, dwSize + 1);
        WinHttpReadData(hRequest, pszOutBuffer, dwSize, &dwDownloaded);
        res += pszOutBuffer;
        delete[] pszOutBuffer;
    } while (dwSize > 0);

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return res;
}

string getAIReply(const string& prompt)
{
    json body;
    body["model"] = "doubao-pro-4k";
    body["messages"] = { { {"role", "user"}, {"content", prompt} } };
    string data = body.dump();

    string resp = httpPost("ark.cn-beijing.volces.com", "/api/v3/chat/completions", data);

    try {
        json j = json::parse(resp);
        return j["choices"][0]["message"]["content"];
    }
    catch (...) {
        return "请求出错：" + resp;
    }
}

bool aiJudge(const string& input, const string& answer)
{
    string prompt = "判断：用户输入【" + input + "】，标准答案【" + answer + "】，只输出true或false";
    string res = getAIReply(prompt);
    return res.find("true") != string::npos;
}

class Word
{
private:
    string eng;
    string chn;
    string sentence;
    int level;
public:
    Word() : level(1) {}
    Word(string e, string c, string s) : eng(e), chn(c), sentence(s), level(1) {}

    string getEng() const { return eng; }
    string getChn() const { return chn; }
    string getSent() const { return sentence; }
    int getLevel() const { return level; }
    void setLevel(int l) { level = l; }
};

class WordBook
{
private:
    vector<Word> words;
    string file = "words.txt";

    void load()
    {
        ifstream ifs(file);
        if (!ifs) return;
        string e, c, s;
        while (getline(ifs, e) && getline(ifs, c) && getline(ifs, s))
            words.emplace_back(e, c, s);
        ifs.close();
    }

    void save()
    {
        ofstream ofs(file);
        for (auto& w : words)
            ofs << w.getEng() << "\n" << w.getChn() << "\n" << w.getSent() << "\n";
        ofs.close();
    }

public:
    WordBook() { load(); srand((unsigned)time(0)); }
    ~WordBook() { save(); }

    void addByAI()
    {
        string e;
        cout << "\n请输入英文单词：";
        cin >> e;

        string info = getAIReply("翻译单词 " + e + "，输出格式：中文释义|例句");
        size_t pos = info.find('|');
        string c = info.substr(0, pos);
        string s = info.substr(pos + 1);

        words.emplace_back(e, c, s);
        cout << "添加成功：" << e << " " << c << endl;
    }

    void test()
    {
        if (words.empty()) { cout << "请先添加单词\n"; return; }

        int idx = rand() % words.size();
        Word& w = words[idx];
        int op;
        cout << "\n1 英译中 | 2 中译英：";
        cin >> op;

        if (op == 1)
        {
            cout << "英文：" << w.getEng() << "\n输入中文：";
            string ans;
            cin >> ans;
            if (aiJudge(ans, w.getChn()))
                cout << "正确！\n", w.setLevel(2);
            else
                cout << "错误，答案：" << w.getChn() << "\n", w.setLevel(0);
        }
        else
        {
            cin.ignore();
            cout << "中文：" << w.getChn() << "\n输入英文：";
            string ans;
            getline(cin, ans);
            if (aiJudge(ans, w.getEng()))
                cout << "正确！\n", w.setLevel(2);
            else
                cout << "错误，答案：" << w.getEng() << "\n", w.setLevel(0);
        }
    }
};

int main()
{
    WordBook wb;
    while (true)
    {
        cout << "\n===== AI 单词记忆系统 =====\n";
        cout << "1. AI 自动添加单词\n";
        cout << "2. 开始测试\n";
        cout << "0. 退出\n";
        cout << "请选择：";
        int op;
        cin >> op;
        if (op == 1) wb.addByAI();
        else if (op == 2) wb.test();
        else break;
    }
    return 0;
}