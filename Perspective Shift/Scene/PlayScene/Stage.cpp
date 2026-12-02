#include"pch.h"
#include "Stage.h"

using namespace DirectX;

/// <summary>
/// コンストラクタ
/// </summary>
/// <param name="pDevice">デバイス</param>
/// <param name="pContext">デバイスコンテキスト</param>
/// <param name="pStates">コモンステート</param>
/// <param name="textureHandle">板ポリゴンのテクスチャ</param>
Yokoyama::Stage::Stage(ID3D11Device* pDevice, ID3D11DeviceContext* pContext, const GameContext& gameContext)
    :m_rotateCount{}
{
    // 板ポリゴンの登録
    RegistingStageData(gameContext);

    // 板ポリゴンの作成
    m_plane = std::make_unique<Yokoyama::Plane>(pDevice, pContext, &gameContext.commonStates, gameContext.textureHandle);

    //外界にフォグをかける
    gameContext.outsideWorldModel->UpdateEffects([&](IEffect* effect)
        {
            auto fog = dynamic_cast<IEffectFog*>(effect);
            if (fog)
            {
                fog->SetFogEnabled(true);
                fog->SetFogStart(gameContext.nearClip);
                fog->SetFogEnd(gameContext.farClip);
                fog->SetFogColor(Colors::Black);
            }
        }
    );

    //ワールド行列の設定
    m_worldStage = SimpleMath::Matrix::CreateScale(STAGESCALE);//ステージの大きさ
    m_worldOutSideWorld = SimpleMath::Matrix::CreateScale(STAGESCALE);//外界の大きさ

}

/// <summary>
/// 更新関数
/// </summary>
/// <param name="gameContext">gameContext</param>
/// <param name="elapsedTime">elapsedTime</param>
void Yokoyama::Stage::Update(const GameContext& gameContext, float elapsedTime)
{
    // ゴールの位置
    SimpleMath::Vector3 goalPosition{};

    //カウントの加算
    m_rotateCount += elapsedTime;

    for (size_t i = 0; i < m_cellDatas.size(); i++)
    {
        //ブロックの回転処理
        if (m_cellDatas[i].cubeEdgeAxis != Yokoyama::CubeEdgeAxis::None && m_rotateCount>=ROTATE_COUNT)
        {
            switch (m_cellDatas[i].cubeEdgeAxis)
            {
            case Yokoyama::CubeEdgeAxis::EdgeX_y0z0:
                m_cellDatas[i].stagePosition.z++;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeX_y0z1;
                m_cellDatas[i].type = AxisXRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeX_y0z1:
                m_cellDatas[i].stagePosition.y--;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeX_y1z1;
                m_cellDatas[i].type = AxisXRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeX_y1z0:
                m_cellDatas[i].stagePosition.y++;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeX_y0z0;
                m_cellDatas[i].type = AxisXRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeX_y1z1:
                m_cellDatas[i].stagePosition.z--;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeX_y1z0;
                m_cellDatas[i].type = AxisXRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeY_x0z0:
                m_cellDatas[i].stagePosition.x--;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeY_x1z0;
                m_cellDatas[i].type = AxisYRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeY_x0z1:
                m_cellDatas[i].stagePosition.z--;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeY_x0z0;
                m_cellDatas[i].type = AxisYRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeY_x1z0:
                m_cellDatas[i].stagePosition.z++;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeY_x1z1;
                m_cellDatas[i].type = AxisYRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeY_x1z1:
                m_cellDatas[i].stagePosition.x++;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeY_x0z1;
                m_cellDatas[i].type = AxisYRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeZ_x0y0:
                m_cellDatas[i].stagePosition.y--;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeZ_x0y1;
                m_cellDatas[i].type = AxisZRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeZ_x0y1:
                m_cellDatas[i].stagePosition.x--;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeZ_x1y1;
                m_cellDatas[i].type = AxisZRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeZ_x1y0:
                m_cellDatas[i].stagePosition.x++;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeZ_x0y0;
                m_cellDatas[i].type = AxisZRotation(m_cellDatas[i].type);
                break;
            case Yokoyama::CubeEdgeAxis::EdgeZ_x1y1:
                m_cellDatas[i].stagePosition.y++;
                m_cellDatas[i].cubeEdgeAxis = Yokoyama::CubeEdgeAxis::EdgeZ_x1y0;
                m_cellDatas[i].type = AxisZRotation(m_cellDatas[i].type);
                break;
            default:
                break;
            }
        }
        // ゴールの位置を設定
        if (m_cellDatas[i].type == CellType::Goal)
        {
            goalPosition = m_cellDatas[i].boundingBox.Center;
        }
    }

    if (m_rotateCount >= ROTATE_COUNT) m_rotateCount = 0;

    //当たり判定の再設定;
    SetBoundingBox();

    // ワールド行列への反映
    m_worldGoal = SimpleMath::Matrix::CreateScale(GOALSCALE) *                               //大きさ
                  SimpleMath::Matrix::CreateRotationY(gameContext.timer.GetTotalSeconds()) * //回転
                  SimpleMath::Matrix::CreateTranslation(goalPosition);                       //位置
}

/// <summary>
/// 描画関数
/// </summary>
/// <param name="gameContext">gameContext</param>
/// <param name="view">ビュー行列</param>
/// <param name="projection">プロゼクション行列</param>
/// <param name="pContext">コンテキスト</param>
void Yokoyama::Stage::Render(const GameContext& gameContext, const DirectX::SimpleMath::Matrix& view, const DirectX::SimpleMath::Matrix& projection, ID3D11DeviceContext* pContext)
{
    // 外界のモデルの描画
    gameContext.outsideWorldModel->Draw(
        gameContext.deviceResources.GetD3DDeviceContext(),
        gameContext.commonStates,
        m_worldOutSideWorld,
        view,
        projection
    );

     // ステージのモデルの描画
    gameContext.stages[gameContext.selectStage]->Draw(
        gameContext.deviceResources.GetD3DDeviceContext(),
        gameContext.commonStates,
        m_worldStage,
        view,
        projection
    );

    // ゴールのモデルの描画
    gameContext.goalModel->Draw(
        gameContext.deviceResources.GetD3DDeviceContext(),
        gameContext.commonStates,
        m_worldGoal,
        view,
        projection
    );

    // 板ポリゴンの描画
    m_plane->Render(pContext, view, projection, m_cellDatas);
}

/// <summary>
/// プレイヤーの初期位置を返す関数
/// </summary>
/// <returns>プレイヤーの初期位置</returns>
DirectX::SimpleMath::Vector3 Yokoyama::Stage::GetPlayerSetPosition()
{
    DirectX::SimpleMath::Vector3 playerPosition{};

    // セルデータの中からプレイヤーの初期位置を探す
    for (size_t i = 0; i < m_cellDatas.size(); i++)
    {
        if (m_cellDatas[i].type == CellType::Player)
        {
            // そのマスの中心にプレイヤーを配置
            playerPosition.x =   CellData::SIZE * m_cellDatas[i].stagePosition.x + CellData::SIZE / 2;
            playerPosition.y =   CellData::SIZE * m_cellDatas[i].stagePosition.y + CellData::SIZE / 2;
            playerPosition.z = -(CellData::SIZE * m_cellDatas[i].stagePosition.z + CellData::SIZE / 2);
            return playerPosition;
        }
    }

    return playerPosition;
}

/// <summary>
/// ステージデータを返す関数
/// </summary>
/// <returns>cellDatas</returns>
std::vector<Yokoyama::CellData> Yokoyama::Stage::GetCellDatas()
{
    return m_cellDatas;
}

/// <summary>
/// ステージ外枠の当たり判定を返す関数
/// </summary>
/// <returns>Yokoyama::WallData</returns>
std::vector<Yokoyama::WallData> Yokoyama::Stage::GetWallData()
{
    return WALL_DATA;
}

/// <summary>
/// セルの場所を変更する
/// </summary>
/// <param name="cellnumber">どのセルか</param>
/// <param name="stagePosition">変更する場所</param>
void Yokoyama::Stage::SetCellPosition(int cellnumber, DirectX::SimpleMath::Vector3 stagePosition)
{
    m_cellDatas[cellnumber].stagePosition = stagePosition;
    SetBoundingBox();
}

/// <summary>
/// セルのタイプを変更する
/// </summary>
/// <param name="cellnumber">どのセルか</param>
/// <param name="type">変更先のType</param>
void Yokoyama::Stage::SetCellType(int cellnumber, Yokoyama::CellType type)
{
    m_cellDatas[cellnumber].type = type;
}

void Yokoyama::Stage::SetEdgeAxis(int cellnumber, Yokoyama::CubeEdgeAxis type)
{
    m_cellDatas[cellnumber].cubeEdgeAxis= type;
}

/// <summary>
/// そのセルを削除する
/// </summary>
/// <param name="cellnumber">消したいセルの番号</param>
void Yokoyama::Stage::DeleteCell(int cellnumber)
{
    auto it = m_cellDatas.begin() + cellnumber;
    m_cellDatas.erase(it);
}

/// <summary>
/// セルの追加
/// </summary>
void Yokoyama::Stage::AddCell()
{
    // ステージ座標0,0,0に追加する
    m_cellDatas.push_back
    (
        Yokoyama::CellData
        { 
            {0,0,0},
            Yokoyama::CellType::Xm,
            Yokoyama::CubeEdgeAxis::None,
            BoundingBox{{CellData::SIZE / 2, CellData::SIZE / 2, -CellData::SIZE / 2}, Yokoyama::CellData::DISTANCE}
        }
    );
}

/// <summary>
/// ステージデータを登録
/// </summary>
void Yokoyama::Stage::RegistingStageData(const GameContext& gameContext)
{
    m_cellDatas = gameContext.saveLoad->GetCellDatas(*gameContext.saveLoad->GetStagesJson(gameContext.selectStage));

    // 当たり判定の登録
    SetBoundingBox();
}

/// <summary>
/// 当たり判定の登録
/// </summary>
void Yokoyama::Stage::SetBoundingBox()
{
    for (size_t i = 0; i < m_cellDatas.size(); i++)
    {
        // プレイヤーの初期位置以外に当たり判定をつける
        // ゴールの当たり判定
        if (m_cellDatas[i].type == CellType::Goal)
        {
            m_cellDatas[i].boundingBox.Center =
                SimpleMath::Vector3{ CellData::SIZE * m_cellDatas[i].stagePosition.x + CellData::SIZE / 2,
                                     CellData::SIZE * m_cellDatas[i].stagePosition.y + CellData::SIZE / 2,
                                   -(CellData::SIZE * m_cellDatas[i].stagePosition.z + CellData::SIZE / 2) };
            m_cellDatas[i].boundingBox.Extents = CellData::GOAL_DISTANCE;
        }
        // 板ポリゴンの当たり判定
        else if (m_cellDatas[i].type != CellType::Player)
        {
            // ステージ座標にあわせたワールド座標の当たり判定
            m_cellDatas[i].boundingBox.Center =
                SimpleMath::Vector3{ CellData::SIZE * m_cellDatas[i].stagePosition.x + CellData::SIZE / 2,
                                     CellData::SIZE * m_cellDatas[i].stagePosition.y + CellData::SIZE / 2,
                                   -(CellData::SIZE * m_cellDatas[i].stagePosition.z + CellData::SIZE / 2) };
        }
    }
}

Yokoyama::CellType Yokoyama::Stage::AxisXRotation(Yokoyama::CellType type)
{
    switch (type)
    {
    case Yokoyama::CellType::Yp:
        return Yokoyama::CellType::Zm;
        break;
    case Yokoyama::CellType::Ym:
        return Yokoyama::CellType::Zp;
        break;
    case Yokoyama::CellType::Zp:
        return Yokoyama::CellType::Yp;
        break;
    case Yokoyama::CellType::Zm:
        return Yokoyama::CellType::Ym;
        break;
    default:
        return type;
        break;
    }
}

Yokoyama::CellType Yokoyama::Stage::AxisYRotation(Yokoyama::CellType type)
{
    switch (type)
    {
    case Yokoyama::CellType::Xp:
        return Yokoyama::CellType::Zp;
        break;
    case Yokoyama::CellType::Xm:
        return Yokoyama::CellType::Zm;
        break;
    case Yokoyama::CellType::Zp:
        return Yokoyama::CellType::Xm;
        break;
    case Yokoyama::CellType::Zm:
        return Yokoyama::CellType::Xp;
        break;
    default:
        return type;
        break;
    }
}

Yokoyama::CellType Yokoyama::Stage::AxisZRotation(Yokoyama::CellType type)
{
    switch (type)
    {
    case Yokoyama::CellType::Yp:
        return Yokoyama::CellType::Xp;
        break;
    case Yokoyama::CellType::Ym:
        return Yokoyama::CellType::Xm;
        break;
    case Yokoyama::CellType::Xp:
        return Yokoyama::CellType::Ym;
        break;
    case Yokoyama::CellType::Xm:
        return Yokoyama::CellType::Yp;
        break;
    default:
        return type;
        break;
    }
}
