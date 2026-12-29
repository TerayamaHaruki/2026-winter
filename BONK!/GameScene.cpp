#include "GameScene.h"
#include "Fighter1.h"
#include "DxLib.h"
#include "SceneController.h"
#include "PauseScene.h"
#include "Input.h"
#include <memory>
#include "Game.h"

namespace
{
	// attackerの攻撃がtargetに当たっているか調べて、当たっていればダメージを与える
	bool CheckAttackHit(FighterBase& attacker, FighterBase& target)
	{
        // ダウン中の相手には、当たらない
        if (target.IsDown() == true)
        {
            return false;
        }

		float al, at, ar, ab; // 攻撃判定の四角形
		if (attacker.GetAttackBox(al, at, ar, ab) == false)
		{
			return false; // 判定が出ていない
		}

		float bl, bt, br, bb; // 相手の体の四角形
		target.GetBodyBox(bl, bt, br, bb);

        // 四角形どうしが重なっているか
        if (al < br && ar > bl && at < bb && ab > bt)
        {
            if (target.IsGuarding() == true)
            {
                // ガードされた: ダメージなし。攻撃した側が下がる
                target.StartGuardStun(attacker.GetAttackGuardStun());
                float dir = -1.0f; // 左へ下がる
                if (target.GetX() < attacker.GetX())
                {
                    dir = 1.0f;    // 相手が左にいるなら、右へ下がる
                }
                float distance = attacker.GetAttackPushBack();
                attacker.StartPushBack(distance, dir);

                // 攻撃した側が、壁まで下がれる距離を調べる
                float ml, mt, mr, mb; // 攻撃した側の体の四角形
                attacker.GetBodyBox(ml, mt, mr, mb);
                float room;
                if (dir > 0.0f)
                {
                    room = Game::kScreenWidth - mr; // 右の壁まで
                }
                else
                {
                    room = ml;                      // 左の壁まで
                }

                // 下がりきれない分は、ガードした側が下がる
                if (room < distance)
                {
                    target.StartPushBack(distance - room, -dir);
                }
            }
            else
            {
                target.TakeDamage(attacker.GetAttackDamage());

                // 浮かせる攻撃なら
                if (attacker.GetAttackLaunch() == true)
                {
                    float dir = -1.0f;

                    if (target.GetX() > attacker.GetX())
                    {
                        dir = 1.0f;
                    }

                    target.StartLaunch(dir);
                }
                // ダウンさせる攻撃なら
                else if (attacker.GetAttackKnockdown() == true)
                {
                    float dir = -1.0f;

                    if (target.GetX() > attacker.GetX())
                    {
                        dir = 1.0f;
                    }

                    target.StartDown(dir);
                }
            }
            attacker.SetAttackHit(); // 同じ攻撃で何回も当たらないようにする
			return true;
        }
        return false;
	}
}

GameScene::GameScene(SceneController& controller)
    : Scene(controller),
    m_frameCount(0),
    m_hitStop(0)
{
    // シーンが作られたときに、プレイヤーなどを準備する
    Init();
}

GameScene::~GameScene()
{
    End();
}

void GameScene::Init()
{
    m_frameCount = 0;
    m_hitStop = 0;
    m_stage.Init();
    // プレイヤー生成
    m_player1 = std::make_unique<Fighter1>();
    m_player2 = std::make_unique<Fighter1>();

	// プレイヤー初期化
	m_player1->Init();
	m_player2->Init();

	// 1P: 左側に立つ。A/D 移動、W ジャンプ、J 弱攻撃、K 強攻撃
	m_player1->SetPosition(200.0f, true);
    m_player1->SetInputPrefix("p1_");

	// 2P: 右側に立つ。←/→ 移動、↑ ジャンプ、, 弱攻撃、. 強攻撃
	m_player2->SetPosition(1000.0f, false);
    m_player2->SetInputPrefix("p2_");
	m_player2->SetColor(GetColor(0, 128, 255));
}

void GameScene::End()
{
	m_player1.reset();
	m_player2.reset();
}

void GameScene::Update(Input& input)
{
    // Pキーでポーズ画面を、ゲームの上に重ねる
    if (input.IsTriggered("pause"))
    {
        m_controller.PushScene(std::make_shared<PauseScene>(m_controller));
        return;
    }

    m_frameCount++;

    if (m_player1 && m_player2)
    {
        // ヒットストップ中は、2人とも動かさない
        if (m_hitStop > 0)
        {
            m_hitStop--;
            return;
        }

        // 相手のほうを向く
        m_player1->FaceTo(m_player2->GetX());
        m_player2->FaceTo(m_player1->GetX());

        m_player1->Update(input);
        m_player2->Update(input);

        // 攻撃が当たったか調べる
        bool hit1 = CheckAttackHit(*m_player1, *m_player2);
        bool hit2 = CheckAttackHit(*m_player2, *m_player1);

        // 当たったら、ゲームを少し止める
        if (hit1 == true || hit2 == true)
        {
            m_hitStop = 3; // 何フレームストップするか
        }
    }
}

void GameScene::Draw()
{
	m_stage.Draw();
    if (m_player1)
    {
        m_player1->Draw();
    }

    if (m_player2)
    {
        m_player2->Draw();
    }

    // HPバー(確認用)
    if (m_player1)
    {
        DrawBox(50, 30, 50 + m_player1->GetHp() * 4, 50, GetColor(0, 255, 0), TRUE);
        DrawBox(50, 30, 450, 50, GetColor(255, 255, 255), FALSE);
    }
    if (m_player2)
    {
        DrawBox(1230 - m_player2->GetHp() * 4, 30, 1230, 50, GetColor(0, 255, 0), TRUE);
        DrawBox(830, 30, 1230, 50, GetColor(255, 255, 255), FALSE);
    }
    // ガード中かどうかの表示(確認用。左上に出す)
    if (m_player1)
    {
        if (m_player1->IsGuarding() == true)
        {
            DrawString(10, 60, "1P GUARD: ON", GetColor(0, 200, 255));
        }
        else
        {
            DrawString(10, 60, "1P GUARD: OFF", GetColor(160, 160, 160));
        }
    }
    if (m_player2)
    {
        if (m_player2->IsGuarding() == true)
        {
            DrawString(10, 80, "2P GUARD: ON", GetColor(0, 200, 255));
        }
        else
        {
            DrawString(10, 80, "2P GUARD: OFF", GetColor(160, 160, 160));
        }
    }
}
