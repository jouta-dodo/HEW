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
    static const int CellSize = 50;
    static const int Width = 52;
    static const int Height = 14;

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

        // 現在のステージの地面は、画面座標Y=650に配置する。ここは基本の地面でどのステージでの共通。
        for (int x = 0; x < Width; ++x)
        {
            SetTile(x, 13, Tile::Ground);
        }

        //現在の配置をマス目へ登録する。
        //m_player = { 11, 11, 2, 2 };
        //m_goal = { 1, 12, 2, 2 };
        //m_star = { 6, 12, 1, 1 };

        //地面以外の足場オブジェクト、このステージは紫の左側にある足場。
        m_groundPlatforms.clear();
        m_groundPlatforms.push_back({ 0, 7, 6, 1 });

        // PC画面内に収まるステージ右端の壁。
        m_walls.clear();
        m_walls.push_back({ 24, 0, 1, 13 });

        // 色付きオブジェクトもステージグリッドで管理する。
        m_objects.clear();
        m_objects.push_back({ { 9, 9, 4, 4 }, Tile::Yellow });
        m_objects.push_back({ { 4, 12, 3, 1 }, Tile::Red });
        m_objects.push_back({ { 11, 11, 4, 2 }, Tile::Red });
        m_objects.push_back({ { 8, 11, 2, 2 }, Tile::Blue });
        m_objects.push_back({ { 6, 7, 3, 1 }, Tile::Purple });
    }

    bool LoadLayoutCSV(const char* filename)
    {
        std::ifstream file(filename);

        if (!file.is_open())
        {
            return false;
        }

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