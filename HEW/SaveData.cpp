/**
 * @file SaveData.cpp
 * @brief SaveDataクラスのメンバ関数実装
 */

#include "SaveData.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <vector>

 /**
  * @brief コンストラクタ
  */
SaveData::SaveData() {
    // 予定している最大ステージ数に合わせてベクターのサイズを確保
    stageDataList.resize(maxStages);
}

void SaveData::ResetAll()
{
    for (int i = 0; i < maxStages; i++)
    {
        stageDataList[i] = StageSaveData{};
    }

    for (int w = 0; w < 6; w++)
    {
        worldUnlockedList[w] = false;
    }
}

bool SaveData::IsWorldUnlocked(int world) const
{
    if (world < 0 || world >= 6)
    {
        return false;
    }
    return worldUnlockedList[world];
}

void SaveData::SetWorldUnlocked(int world, bool unlocked)
{
    if (world < 0 || world >= 6)
    {
        return;
    }
    worldUnlockedList[world] = unlocked;
}

/**
 * @brief 指定ステージのデータを取得
 */
StageSaveData& SaveData::GetStageData(int stageIndex) {
    // 範囲外アクセスを防ぐためのガード処理
    if (stageIndex < 0 || stageIndex >= maxStages) {
        std::cout << "[SaveData] 警告: 無効なステージインデックスが指定されました: " << stageIndex << "\n";
        static StageSaveData dummy; // 範囲外の場合はダミーを返す
        return dummy;
    }
    return stageDataList[stageIndex];
}

/**
 * @brief セーブ処理（テキスト形式でファイル出力）
 * フォーマット: [クリアフラグ] [スター1] [スター2] [スター3] [総スター数]
 */
bool SaveData::Save() {
    std::ofstream file(saveFileName);

    if (!file.is_open())
    {
        std::cout << "[SaveData] エラー: savedata.csvを書けませんでした。\n";
        return false;
    }

    file << "stage,cleared,star1_action,star2_puzzle,star3_time,earned_stars\n";

    for (int i = 0; i < maxStages; i++)
    {
        file << (i + 1) << ","
             << (stageDataList[i].isCleared ? 1 : 0) << ","
             << (stageDataList[i].star1_action ? 1 : 0) << ","
             << (stageDataList[i].star2_puzzle ? 1 : 0) << ","
             << (stageDataList[i].star3_time ? 1 : 0) << ","
             << stageDataList[i].earnedStars << "\n";
    }

    // 解放済みの世界の行（worlds,0,1,0,0,0,0）
    file << "worlds";
    for (int w = 0; w < 6; w++)
    {
        file << "," << (worldUnlockedList[w] ? 1 : 0);
    }
    file << "\n";

    file.close();
    std::cout << "[SaveData] savedata.csvへセーブしました。\n";
    return true;
}

/**
 * @brief ロード処理（テキストファイルからの読み込み）
 */
bool SaveData::Load() {
    ResetAll();

    std::ifstream file(saveFileName);

    if (file.is_open())
    {
        std::string line;
        int rowCount = 0;
        bool hasHeader = false;

        while (std::getline(file, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }

            if (line.empty())
            {
                continue;
            }

            if (!hasHeader)
            {
                if (line.size() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF)
                {
                    line.erase(0, 3);
                }

                hasHeader = true;

                if (line.find("stage") != std::string::npos)
                {
                    continue;
                }
            }

            std::stringstream stream(line);
            std::string value;
            std::vector<std::string> fields;

            while (std::getline(stream, value, ','))
            {
                fields.push_back(value);
            }

            // 解放済みの世界の行
            if (fields.size() == 7 && fields[0] == "worlds")
            {
                for (int w = 0; w < 6; w++)
                {
                    worldUnlockedList[w] = (fields[w + 1] == "1");
                }
                continue;
            }

            if (fields.size() != 6)
            {
                continue;
            }

            try
            {
                const int stageNumber = std::stoi(fields[0]);

                if (stageNumber < 1 || stageNumber > maxStages)
                {
                    continue;
                }

                int cleared = std::stoi(fields[1]);
                int star1 = std::stoi(fields[2]);
                int star2 = std::stoi(fields[3]);
                int star3 = std::stoi(fields[4]);

                if (cleared < 0 || cleared > 1 ||
                    star1 < 0 || star1 > 1 ||
                    star2 < 0 || star2 > 1 ||
                    star3 < 0 || star3 > 1)
                {
                    continue;
                }

                StageSaveData& data =
                    stageDataList[stageNumber - 1];

                data.isCleared = cleared != 0;
                data.star1_action = star1 != 0;
                data.star2_puzzle = star2 != 0;
                data.star3_time = star3 != 0;
                data.earnedStars =
                    star1 + star2 + star3;

                rowCount++;
            }
            catch (const std::exception&)
            {
                continue;
            }
        }

        file.close();
        std::cout << "[SaveData] savedata.csvをロードしました。\n";
        return rowCount > 0;
    }

    std::ifstream legacyFile(legacySaveFileName);

    if (legacyFile.is_open())
    {
        for (int i = 0; i < maxStages; i++)
        {
            if (!(legacyFile >> stageDataList[i].isCleared
                >> stageDataList[i].star1_action
                >> stageDataList[i].star2_puzzle
                >> stageDataList[i].star3_time
                >> stageDataList[i].earnedStars))
            {
                break;
            }
        }

        legacyFile.close();
        Save();
        std::cout << "[SaveData] savedata.txtからsavedata.csvへ移行しました。\n";
        return true;
    }

    Save();
    std::cout << "[SaveData] 新しいsavedata.csvを作成しました。\n";
    return true;
}

/**
 * @brief デバッグ用：セーブ状況のコンソール出力
 */
void SaveData::PrintDebug() const {
    std::cout << "========== 【 SaveData Debug Info 】 ==========\n";
    for (int i = 0; i < maxStages; i++) {
        std::cout << " ステージ " << (i + 1)
            << " | クリア: " << (stageDataList[i].isCleared ? "〇" : "×")
            << " | 獲得スター: " << stageDataList[i].earnedStars << "/3"
            << " [内訳 - アクション:" << stageDataList[i].star1_action
            << ", パズル空白:" << stageDataList[i].star2_puzzle
            << ", 制限時間:" << stageDataList[i].star3_time << "]\n";
    }
    std::cout << "===============================================\n";
}