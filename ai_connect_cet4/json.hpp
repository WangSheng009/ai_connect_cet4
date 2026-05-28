#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
using namespace std;

const string API_KEY = "ark-922f950f-4067-4546-8f0c-45d18229139c-07764";
const string MODEL_ID = "ep-20260514181002-g7mzn";

// 手动发送火山方舟POST请求，不用json库
string httpPost(const string& prompt)
{
    string body = R"({"model":")" + MODEL_ID + R"(","messages":[{"role":"user","content":")" + prompt + R"("}]})";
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

    WinHttpSendRequest(hRequest, NULL, 0, (LPVOID)body.c_str(), (DWORD)body.size(), (DWORD)body.size(), 0);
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

// 手动截取AI回答，不依赖json库
string getAIReply(const string& prompt)
{
    string raw = httpPost(prompt);
    size_t start = raw.find("\"content\":\"");
    if (start == string::npos) return "";
    start += 10;
    size_t end = raw.find("\"", start);
    if (end == string::npos) return "";
    string ans = raw.substr(start, end - start);
    // 简单转义处理
    while (true)
    {
        size_t pos = ans.find("\\n");
        if (pos == string::npos) break;
        ans.replace(pos, 2, "\n");
    }
    return ans;
}

bool aiJudge(const string& input, const string& answer)
{
    string res = getAIReply("只输出true或false：判断【" + input + "】和【" + answer + "】语义是否相近");
    return res.find("true") != string::npos;
}

class Word
{
private:
    string eng, chn, sentence;
    int level;
public:
    Word() : level(1) {}
    Word(string e, string c, string s) : eng(e), chn(c), sentence(s), level(1) {}
    string getEng() const { return eng; }
    string getChn() const { return chn; }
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
    }
    void save()
    {
        ofstream ofs(file);
        for (auto& w : words)
            ofs << w.getEng() << "\n" << w.getChn() << "\n" << w.getSentence() << "\n";
    }
public:
    WordBook() { load(); srand((unsigned)time(0)); }
    ~WordBook() { save(); }
    void addByAI()
    {
        string e;
        cout << "输入单词："; cin >> e;
        string info = getAIReply("翻译" + e + "，严格按格式输出：中文释义|例句");
        size_t p = info.find('|');
        if (p == string::npos) { cout << "AI返回格式异常\n"; return; }
        words.emplace_back(e, info.substr(0, p), info.substr(p + 1));
        cout << "添加成功\n";
    }
    void test()
    {
        if (words.empty()) { cout << "请先添加单词\n"; return; }
        int idx = rand() % words.size();
        Word& w = words[idx];
        int op;
        cout << "1英译中 2中译英："; cin >> op;
        string ans;
        if (op == 1)
        {
            cout << "英文：" << w.getEng() << " 输入中文："; cin >> ans;
            if (aiJudge(ans, w.getChn())) cout << "正确\n", w.setLevel(2);
            else cout << "错误：" << w.getChn() << "\n";
        }
        else
        {
            cin.ignore();
            cout << "中文：" << w.getChn() << " 输入英文："; getline(cin, ans);
            if (aiJudge(ans, w.getEng())) cout << "正确\n", w.setLevel(2);
            else cout << "错误：" << w.getEng() << "\n";
        }
    }
};

int main()
{
    WordBook wb;
    int op;
    while (true)
    {
        cout << "\n===== AI四级单词记忆系统 =====\n1 添加单词\n2 开始测试\n0 退出\n请选择：";
        cin >> op;
        if (op == 1) wb.addByAI();
        else if (op == 2) wb.test();
        else break;
    }
    return 0;
}