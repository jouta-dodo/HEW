#include "StageSession.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

// ======================================================================
// ステージごとのCSVを読むための小さな関数（このファイルの中だけで使う）
// ======================================================================
namespace
{
    // 行末の \r と、1行目の UTF-8 BOM を取り除く
    void CleanLine(std::string& line, bool isFirstLine)
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        if (isFirstLine && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF)
        {
            line.erase(0, 3);
        }
    }

    // 空行か「#」のコメント行なら true
    bool IsSkipLine(const std::string& line)
    {
        const size_t first = line.find_first_not_of(" \t");
        return first == std::string::npos || line[first] == '#';
    }

    // 1行の文字列をワイド文字へ変換する。
    // まず UTF-8 として読み、ダメなら Shift-JIS（Excel で保存した場合）として読む。
    std::wstring DecodeLine(const std::string& text)
    {
        if (text.empty())
        {
            return std::wstring();
        }

        UINT codePage = CP_UTF8;
        int length = MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS,
            text.c_str(), static_cast<int>(text.size()), nullptr, 0);

        if (length == 0)
        {
            codePage = 932;
            length = MultiByteToWideChar(
                932, 0,
                text.c_str(), static_cast<int>(text.size()), nullptr, 0);
        }

        std::wstring result(length, L'\0');
        MultiByteToWideChar(
            codePage, 0,
            text.c_str(), static_cast<int>(text.size()), &result[0], length);
        return result;
    }

    // ワイド文字をコンソール表示用（Shift-JIS）に変換する
    std::string ToConsoleText(const std::wstring& text)
    {
        if (text.empty())
        {
            return std::string();
        }

        const int length = WideCharToMultiByte(
            CP_ACP, 0, text.c_str(), static_cast<int>(text.size()),
            nullptr, 0, nullptr, nullptr);
        std::string result(length, '\0');
        WideCharToMultiByte(
            CP_ACP, 0, text.c_str(), static_cast<int>(text.size()),
            &result[0], length, nullptr, nullptr);
        return result;
    }

    // 前後の空白を取り除く
    std::wstring Trim(const std::wstring& text)
    {
        const size_t first = text.find_first_not_of(L" \t");
        if (first == std::wstring::npos)
        {
            return std::wstring();
        }
        const size_t last = text.find_last_not_of(L" \t");
        return text.substr(first, last - first + 1);
    }

    // 盤面.csv（5列×3行、値は BoardCode）を読み込む。
    // 失敗した時は false を返し、out は変更しない。
    bool LoadBoardCSV(const std::wstring& path,
        int out[GRID_HEIGHT][GRID_WIDTH])
    {
        std::ifstream file(path.c_str(), std::ios::binary);
        if (!file.is_open())
        {
            return false;
        }

        int board[GRID_HEIGHT][GRID_WIDTH] = {};
        std::string line;
        int row = 0;
        bool isFirstLine = true;

        while (std::getline(file, line))
        {
            CleanLine(line, isFirstLine);
            isFirstLine = false;

            if (IsSkipLine(line))
            {
                continue;
            }

            if (row >= GRID_HEIGHT)
            {
                std::cout << "[StageSession] 盤面.csv の行数が3行を超えています。\n";
                return false;
            }

            std::stringstream stream(line);
            std::string value;
            int column = 0;

            while (std::getline(stream, value, ','))
            {
                if (column >= GRID_WIDTH)
                {
                    std::cout << "[StageSession] 盤面.csv の列数が5列を超えています。\n";
                    return false;
                }

                try
                {
                    const int number = std::stoi(value);

                    if (number != BoardCode::None &&
                        number != BoardCode::Red &&
                        number != BoardCode::Blue &&
                        number != BoardCode::Yellow &&
                        number != BoardCode::Wall)
                    {
                        std::cout << "[StageSession] 盤面.csv に使えない数字があります。"
                            << " 行=" << (row + 1) << " 列=" << (column + 1)
                            << " 値=" << number << "\n";
                        return false;
                    }

                    board[row][column] = number;
                }
                catch (const std::exception&)
                {
                    std::cout << "[StageSession] 盤面.csv に数字以外があります。"
                        << " 行=" << (row + 1) << " 列=" << (column + 1) << "\n";
                    return false;
                }

                column++;
            }

            if (column != GRID_WIDTH)
            {
                std::cout << "[StageSession] 盤面.csv の列数が5列ではありません。"
                    << " 行=" << (row + 1) << "\n";
                return false;
            }

            row++;
        }

        if (row != GRID_HEIGHT)
        {
            std::cout << "[StageSession] 盤面.csv の行数が3行ではありません。\n";
            return false;
        }

        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            for (int x = 0; x < GRID_WIDTH; x++)
            {
                out[y][x] = board[y][x];
            }
        }
        return true;
    }

    // 設定.csv（「項目,値」の形）を読み込む。
    // 知らない項目や読めない値は、表示だけして無視する（その項目は初期値のまま）。
    bool LoadSettingsCSV(const std::wstring& path, StageSettings& settings)
    {
        std::ifstream file(path.c_str(), std::ios::binary);
        if (!file.is_open())
        {
            return false;
        }

        std::string line;
        bool isFirstLine = true;

        while (std::getline(file, line))
        {
            CleanLine(line, isFirstLine);
            isFirstLine = false;

            if (IsSkipLine(line))
            {
                continue;
            }

            const std::wstring wideLine = DecodeLine(line);
            const size_t comma = wideLine.find(L',');
            if (comma == std::wstring::npos)
            {
                std::cout << "[StageSession] 設定.csv の行に「,」がありません: "
                    << ToConsoleText(wideLine) << "\n";
                continue;
            }

            const std::wstring key = Trim(wideLine.substr(0, comma));
            std::wstring value = Trim(wideLine.substr(comma + 1));

            // Excel で保存すると後ろに「,,」が付くことがあるので切り落とす
            const size_t extraComma = value.find(L',');
            if (extraComma != std::wstring::npos)
            {
                value = Trim(value.substr(0, extraComma));
            }

            try
            {
                if (key == L"ティック間隔(秒)")
                {
                    settings.tickInterval = std::stof(value);
                }
                else if (key == L"スター3の条件")
                {
                    if (value == L"周回数以内")
                    {
                        settings.star3Type = StageSettings::Star3Type::TickLoops;
                    }
                    else if (value == L"ブロック数以内")
                    {
                        settings.star3Type = StageSettings::Star3Type::BlockCount;
                    }
                    else
                    {
                        std::cout << "[StageSession] スター3の条件が分かりません: "
                            << ToConsoleText(value)
                            << "（「周回数以内」か「ブロック数以内」）\n";
                    }
                }
                else if (key == L"スター3の値")
                {
                    settings.star3Value = std::stoi(value);
                }
                else
                {
                    std::cout << "[StageSession] 設定.csv の知らない項目です: "
                        << ToConsoleText(key) << "\n";
                }
            }
            catch (const std::exception&)
            {
                std::cout << "[StageSession] 設定.csv の値を数字にできません: "
                    << ToConsoleText(key) << "\n";
            }
        }

        return true;
    }
}

// ======================================================================

std::wstring StageSession::GetStageFolder(int stageIndex)
{
    // stageIndex は0始まり、フォルダ名は1始まりの2桁（stage01～stage33）
    wchar_t folder[64];
    swprintf_s(folder, L"stages\\stage%02d\\", stageIndex + 1);
    return folder;
}

StageSession::StageSession(int index)
    : stageIndex(index)
{
    const std::wstring folder = GetStageFolder(stageIndex);
    const int stageNumber = stageIndex + 1;

    // ---- 地形.csv（アクション画面の配置） ----
    // 読めない時は、共通の assets\stage_layout.csv → 既定配置 の順で代わりに使う。
    bool layoutLoaded = stageGrid.LoadLayoutCSV(folder + L"地形.csv");

    if (!layoutLoaded)
    {
        std::cout << "[StageSession] ステージ" << stageNumber
            << "の 地形.csv を読み込めませんでした。共通の配置を使います。\n";

        layoutLoaded = stageGrid.LoadLayoutCSV("assets\\stage_layout.csv");
    }

    if (!layoutLoaded)
    {
        layoutLoaded = stageGrid.LoadLayoutCSV(
            "..\\..\\assets\\stage_layout.csv");
    }

    if (!layoutLoaded)
    {
        stageGrid.Initialize();
    }

    // ---- ブロック.csv（使えるブロック） ----
    // 読めない時は、共通の assets\stage1.csv を使う。
    if (!blockData.LoadBlockCSV(folder + L"ブロック.csv"))
    {
        std::cout << "[StageSession] ステージ" << stageNumber
            << "の ブロック.csv を読み込めませんでした。assets\\stage1.csv を使います。\n";

        blockData = CSVLoad();
        blockData.LoadBlockCSV("assets/stage1.csv");
    }

    // ---- 盤面.csv（壁と変色ギミック） ----
    // 読めない時は、PlacementSimulator の既定の盤面を使う。
    int board[GRID_HEIGHT][GRID_WIDTH];
    PlacementSimulator::GetDefaultBoard(board);

    if (!LoadBoardCSV(folder + L"盤面.csv", board))
    {
        std::cout << "[StageSession] ステージ" << stageNumber
            << "の 盤面.csv を読み込めませんでした。既定の盤面を使います。\n";
    }

    simulator.SetupStage(blockData, board);

    // ---- 設定.csv（ティック間隔、スター3の条件） ----
    // 読めない時は、StageSettings の初期値を使う。
    if (!LoadSettingsCSV(folder + L"設定.csv", settings))
    {
        std::cout << "[StageSession] ステージ" << stageNumber
            << "の 設定.csv を読み込めませんでした。初期設定を使います。\n";
    }

    // セーブデータから、取得済みのスターを復元する。
    saveData.Load();

    const StageSaveData& stageData =
        saveData.GetStageData(stageIndex);

    stageStarCollected = stageData.star1_action;
    clearStarCollected = stageData.star2_puzzle;
    tickStarCollected = stageData.star3_time;
}

int StageSession::CollectedStarCount() const
{
    return (stageStarCollected ? 1 : 0) +
        (clearStarCollected ? 1 : 0) +
        (tickStarCollected ? 1 : 0);
}

void StageSession::SaveProgress()
{
    StageSaveData& stageData =
        saveData.GetStageData(stageIndex);

    stageData.star1_action = stageStarCollected;
    stageData.star2_puzzle = clearStarCollected;
    stageData.star3_time = tickStarCollected;
    stageData.earnedStars = CollectedStarCount();
    stageData.isCleared = clearStarCollected;
    saveData.Save();
}
