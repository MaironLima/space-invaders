#include "RankingClient.h"
#include "Constants.h"
#include "Exceptions.h"
#include <cstdlib>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

namespace
{
    struct Handle
    {
        HINTERNET h;
        ~Handle()
        {
            if (h)
                WinHttpCloseHandle(h);
        }
    };

    // ponytail: so HTTP; para HTTPS passar WINHTTP_FLAG_SECURE no WinHttpOpenRequest
    std::string request(const wchar_t *method, const std::wstring &path, const std::string &body = "")
    {
        Handle session{WinHttpOpen(L"SpaceInvaders/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                   WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};
        if (!session.h)
            throw NetworkException("nao foi possivel iniciar o WinHTTP");
        WinHttpSetTimeouts(session.h, 3000, 3000, 3000, 3000);

        Handle conn{WinHttpConnect(session.h, Cfg::RANKING_HOST, Cfg::RANKING_PORT, 0)};
        Handle req{conn.h ? WinHttpOpenRequest(conn.h, method, path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                               WINHTTP_DEFAULT_ACCEPT_TYPES, 0)
                          : nullptr};

        const wchar_t *headers = body.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : L"Content-Type: application/json\r\n";
        DWORD size = static_cast<DWORD>(body.size());
        if (!req.h ||
            !WinHttpSendRequest(req.h, headers, body.empty() ? 0 : DWORD(-1),
                                const_cast<char *>(body.data()), size, size, 0) ||
            !WinHttpReceiveResponse(req.h, nullptr))
            throw NetworkException("servidor de ranking indisponivel");

        DWORD status = 0, len = sizeof(status);
        WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &len, WINHTTP_NO_HEADER_INDEX);

        std::string out;
        DWORD avail = 0;
        while (WinHttpQueryDataAvailable(req.h, &avail) && avail > 0)
        {
            std::string buf(avail, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(req.h, buf.data(), avail, &read))
                break;
            out.append(buf, 0, read);
        }

        if (status < 200 || status >= 300)
            throw NetworkException("servidor respondeu " + std::to_string(status) + ": " + out);
        return out;
    }
}
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>

// No browser a rede e o fetch() do JavaScript, sempre assincrono. A resposta vai para
// uma variavel global que pollTop() le a cada quadro: "1" + JSON se deu certo, "0" + erro se nao.
// Um contador descarta a resposta de uma requisicao antiga se outra comecou depois.
EM_JS_DEPS(ranking, "$UTF8ToString,$stringToNewUTF8");

EM_JS(void, js_ranking_start, (const char *body), {
    const payload = body ? UTF8ToString(body) : null;
    const id = (globalThis.__rankingSeq = (globalThis.__rankingSeq || 0) + 1);
    globalThis.__rankingResult = null;
    (async () => {
        let res;
        try {
            if (payload) {
                const r = await fetch('/scores', {method : 'POST', headers : {'Content-Type' : 'application/json'}, body : payload});
                if (!r.ok) throw new Error('servidor respondeu ' + r.status + ': ' + await r.text());
            }
            const r = await fetch('/scores?limit=10');
            if (!r.ok) throw new Error('servidor respondeu ' + r.status);
            res = '1' + await r.text();
        } catch (e) {
            res = '0' + e.message;
        }
        if (id === globalThis.__rankingSeq) globalThis.__rankingResult = res;
    })();
});

EM_JS(char *, js_ranking_poll, (), {
    const r = globalThis.__rankingResult;
    if (r == null) return 0;
    globalThis.__rankingResult = null;
    return stringToNewUTF8(r);
});

namespace
{
    std::string request(const wchar_t *, const std::wstring &, const std::string & = "")
    {
        throw NetworkException("no browser use startTop/pollTop");
    }
}
#else
namespace
{
    // ponytail: no desktop o ranking online so existe no Windows (WinHTTP); Linux/macOS rodam sem ranking
    std::string request(const wchar_t *, const std::wstring &, const std::string & = "")
    {
        throw NetworkException("ranking online disponivel apenas no Windows e no browser");
    }
}
#endif

#ifndef __EMSCRIPTEN__
#include <chrono>
#include <future>
#endif

namespace RankingClient
{
    static std::string scoreJson(const ScoreEntry &entry)
    {
        std::string name;
        for (char c : entry.playerName)
        {
            if (c == '"' || c == '\\')
                name += '\\';
            name += c;
        }
        return "{\"name\":\"" + name + "\",\"score\":" + std::to_string(entry.score) + "}";
    }

    void submitScore(const ScoreEntry &entry)
    {
        request(L"POST", L"/scores", scoreJson(entry));
    }

#ifdef __EMSCRIPTEN__
    void startTop(std::optional<ScoreEntry> submit)
    {
        js_ranking_start(submit ? scoreJson(*submit).c_str() : nullptr);
    }

    std::optional<std::vector<ScoreEntry>> pollTop()
    {
        char *raw = js_ranking_poll();
        if (!raw)
            return std::nullopt;
        std::string res(raw);
        std::free(raw);
        if (res.empty() || res[0] != '1')
            throw NetworkException(res.empty() ? "resposta vazia" : res.substr(1));
        return parseScores(res.substr(1));
    }
#else
    // A rede roda em outra thread para a janela nao travar.
    static std::future<std::vector<ScoreEntry>> s_task;

    void startTop(std::optional<ScoreEntry> submit)
    {
        // ponytail: se uma requisicao anterior ainda estiver pendente, isto espera ela (max ~3s de timeout)
        s_task = std::async(std::launch::async, [submit]
                            {
            if (submit)
                submitScore(*submit);
            return fetchTop(10); });
    }

    std::optional<std::vector<ScoreEntry>> pollTop()
    {
        if (!s_task.valid() || s_task.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return std::nullopt;
        return s_task.get();
    }
#endif

    std::vector<ScoreEntry> fetchTop(int n)
    {
        return parseScores(request(L"GET", L"/scores?limit=" + std::to_wstring(n)));
    }

    // ponytail: parser minimo para o formato fixo do nosso servidor, nao e JSON generico
    std::vector<ScoreEntry> parseScores(const std::string &json)
    {
        const std::string nameKey = "\"name\":\"", scoreKey = "\"score\":";
        std::vector<ScoreEntry> out;
        size_t pos = 0;
        while ((pos = json.find(nameKey, pos)) != std::string::npos)
        {
            pos += nameKey.size();
            ScoreEntry e;
            while (pos < json.size() && json[pos] != '"')
            {
                char c = json[pos++];
                if (c == '\\' && pos < json.size())
                {
                    c = json[pos++];
                    if (c == 'u') // \uXXXX: a fonte do jogo nao desenha mesmo
                    {
                        pos += 4;
                        c = '?';
                    }
                }
                e.playerName += c;
            }
            size_t s = json.find(scoreKey, pos);
            if (s == std::string::npos)
                throw NetworkException("resposta invalida do ranking");
            try
            {
                e.score = std::stoi(json.substr(s + scoreKey.size(), 12));
            }
            catch (const std::exception &)
            {
                throw NetworkException("resposta invalida do ranking");
            }
            pos = s;
            out.push_back(std::move(e));
        }
        return out;
    }
}
