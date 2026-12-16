#pragma once

#pragma once

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// ステージ上の配置をグリッド座標で管理するクラス。
//
// 使い方:
//   StageGrid stage;
//   StageGrid::Rect player = stage.GetPlayer();
//   float x = stage.ToWorldX(player.x);
//   float y = stage.ToWorldY(player.y);
//
// グリッド座標の原点は画面左上です。1マスは CellSize ピクセルで、
// GetTile/SetTile は1マス単位、Rect の x/y/width/height もマス単位です。
// GetGroundPlatforms() で取得できる足場も同じグリッド座標で管理します。
// LoadLayoutCSV() は「種類,x,y,幅,高さ」形式のCSVを読み込みます。
// 種類は player / star / goal / platform / wall / red / blue / yellow / purple です。
// ステージを初期状態へ戻す場合は Initialize() を呼び出してください。
class StageGrid
{
public:
    // ステージ管理用の1マスの大きさ。
    // パズル用のグリッドとは別の座標系として扱う。
        static const int CellSize = 25;
    static const int Width = 104;
    static const int Height = 28;

    struct Rect
    {
        int x;
        int y;
        int width;
        int height;
    };

    enum class Tile
    {
        Empty,
        Ground,
        Goal,
        Player,
        Star,
        Red,
        Blue,
        Yellow,
        Purple
    };

    struct ColoredObject
    {
        Rect bounds;
        Tile tile;
    };

    StageGrid()
    {
        Initialize();
    }

    void Initialize()
    {
        m_tiles.assign(
            Width * Height,
            Tile::Empty);

        // 地面は Y=650（26行目）
        for (int x = 0; x < Width; ++x)
        {
            SetTile(x, 26, Tile::Ground);
        }

        m_player = { 2, 22, 4, 4 };
        m_goal = { 6, 8, 6, 6 };
        m_star = { 39, 12, 3, 3 };

        m_groundPlatforms.clear();
        m_groundPlatforms.push_back({ 0, 14, 15, 3 });

        m_walls.clear();
        m_walls.push_back({ 48, 0, 2, 26 });

        m_objects.clear();
        m_objects.push_back({ { 15, 14, 9, 3 }, Tile::Purple });
        m_objects.push_back({ { 24, 17, 12, 9 }, Tile::Yellow });
        m_objects.push_back({ { 18, 20, 12, 6 }, Tile::Blue });
        m_objects.push_back({ { 30, 20, 12, 6 }, Tile::Red });
        m_objects.push_back({ { 9, 23, 9, 3 }, Tile::Red });
    }

    bool LoadLayoutCSV(const char* filename)
    {
        std::ifstream file(filename);

        if (!file.is_open())
        {
            return false;
        }

        return LoadLayoutStream(file);
    }

    // 日本語を含むパス用（例：L"stages\\stage01\\地形.csv"）。
    // StageSession がステージごとの 地形.csv を読む時に使う。
    bool LoadLayoutCSV(const std::wstring& filename)
    {
        std::ifstream file(filename.c_str());

        if (!file.is_open())
        {
            return false;
        }

        return LoadLayoutStream(file);
    }

private:
    // 開いたファイルから配置を読み込む共通処理。
    // UTF-8 BOM付きでも、BOMなし（Shift-JIS）でも読める。
    bool LoadLayoutStream(std::istream& file)
    {
        Initialize();
        m_groundPlatforms.clear();
        m_walls.clear();
        m_objects.clear();

        std::string line;
        int lineNumber = 0;

        while (std::getline(file, line))
        {
            ++lineNumber;

            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }

            // 1行目の先頭にある UTF-8 BOM を取り除く
            if (lineNumber == 1 && line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF)
            {
                line.erase(0, 3);
            }

            const size_t first =
                line.find_first_not_of(" \t");

            if (first == std::string::npos ||
                line[first] == '#')
            {
                continue;
            }

            std::stringstream stream(line);
            std::string type;
            std::string value;
            int values[4] = {};

            if (!std::getline(stream, type, ','))
            {
                Initialize();
                return false;
            }

            const size_t typeFirst =
                type.find_first_not_of(" \t");
            const size_t typeLast =
                type.find_last_not_of(" \t");

            if (typeFirst == std::string::npos)
            {
                Initialize();
                return false;
            }

            type = type.substr(
                typeFirst,
                typeLast - typeFirst + 1);

            for (int i = 0; i < 4; ++i)
            {
                if (!std::getline(stream, value, ','))
                {
                    Initialize();
                    return false;
                }

                try
                {
                    const size_t valueFirst =
                        value.find_first_not_of(" \t");
                    const size_t valueLast =
                        value.find_last_not_of(" \t");

                    if (valueFirst == std::string::npos)
                    {
                        Initialize();
                        return false;
                    }

                    value = value.substr(
                        valueFirst,
                        valueLast - valueFirst + 1);

                    size_t convertedLength = 0;
                    values[i] = std::stoi(value, &convertedLength);

                    if (convertedLength != value.size())
                    {
                        Initialize();
                        return false;
                    }
                }
                catch (const std::exception&)
                {
                    Initialize();
                    return false;
                }
            }

            if (values[0] < 0 || values[1] < 0 ||
                values[2] <= 0 || values[3] <= 0 ||
                values[0] >= Width ||
                values[1] >= Height)
            {
                Initialize();
                return false;
            }

            Rect bounds = {
                values[0],
                values[1],
                values[2],
                values[3]
            };

            if (type == "player")
            {
                m_player = bounds;
            }
            else if (type == "star")
            {
                m_star = bounds;
            }
            else if (type == "goal")
            {
                m_goal = bounds;
            }
            else if (type == "platform" || type == "ground")
            {
                m_groundPlatforms.push_back(bounds);
            }
            else if (type == "wall")
            {
                m_walls.push_back(bounds);
            }
            else
            {
                Tile tile;

                if (type == "red")
                {
                    tile = Tile::Red;
                }
                else if (type == "blue")
                {
                    tile = Tile::Blue;
                }
                else if (type == "yellow")
                {
                    tile = Tile::Yellow;
                }
                else if (type == "purple")
                {
                    tile = Tile::Purple;
                }
                else
                {
                    Initialize();
                    return false;
                }

                m_objects.push_back({ bounds, tile });
            }
        }

        return true;
    }

public:
    Tile GetTile(int x, int y) const
    {
        if (!IsInside(x, y))
        {
            return Tile::Empty;
        }

        return m_tiles[y * Width + x];
    }

    void SetTile(int x, int y, Tile tile)
    {
        if (IsInside(x, y))
        {
            m_tiles[y * Width + x] = tile;
        }
    }

    Rect GetPlayer() const
    {
        return m_player;
    }

    Rect GetGoal() const
    {
        return m_goal;
    }

    Rect GetStar() const
    {
        return m_star;
    }

    const std::vector<Rect>& GetGroundPlatforms() const
    {
        return m_groundPlatforms;
    }

    const std::vector<Rect>& GetWalls() const
    {
        return m_walls;
    }

    const std::vector<ColoredObject>& GetColoredObjects() const
    {
        return m_objects;
    }

    float ToWorldX(int gridX) const
    {
        return static_cast<float>(gridX * CellSize);
    }

    float ToWorldY(int gridY) const
    {
        return static_cast<float>(gridY * CellSize);
    }

    float ToWorldSize(int gridSize) const
    {
        return static_cast<float>(gridSize * CellSize);
    }

private:
    bool IsInside(int x, int y) const
    {
        return x >= 0 &&
               x < Width &&
               y >= 0 &&
               y < Height;
    }

    std::vector<Tile> m_tiles;
    std::vector<Rect> m_groundPlatforms;
    std::vector<Rect> m_walls;
    std::vector<ColoredObject> m_objects;

    Rect m_player;
    Rect m_goal;
    Rect m_star;
};