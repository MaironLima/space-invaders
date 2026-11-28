#pragma once
#include <optional>
#include <string>
#include <vector>

struct ScoreEntry
{
    std::string playerName;
    int score = 0;
};

// Cliente REST do ranking online (servidor em server/).
// Desktop Windows: WinHTTP. Browser: fetch() do proprio browser, no mesmo endereco do jogo.
// Falha de rede ou resposta de erro -> NetworkException.
namespace RankingClient
{
    // Bloqueantes (so desktop).
    void submitScore(const ScoreEntry &entry);
    std::vector<ScoreEntry> fetchTop(int n = 10);

    // Sem travar o jogo: envia a pontuacao (se houver) e busca o top 10 em segundo plano.
    // pollTop() devolve nullopt enquanto nao terminou; se a rede falhou, lanca NetworkException.
    void startTop(std::optional<ScoreEntry> submit);
    std::optional<std::vector<ScoreEntry>> pollTop();

    // Separado da rede para poder ser testado: le o JSON devolvido por GET /scores.
    std::vector<ScoreEntry> parseScores(const std::string &json);
}
