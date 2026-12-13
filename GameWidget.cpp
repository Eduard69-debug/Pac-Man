#include "GameWidget.h"
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QFont>
#include <algorithm>

GameWidget::GameWidget(QWidget* parent) : QWidget(parent) {
    int viewW = Config::COLS * Config::TILE_SIZE + 4;
    int viewH = Config::ROWS * Config::TILE_SIZE + 4;

    setFixedSize(viewW, viewH + 38);
    setStyleSheet("background-color: #111111; color: white;");

    m_scoreLabel = new QLabel("Score: 0", this);
    m_scoreLabel->setFont(QFont("Arial", 12, QFont::Bold));
    m_scoreLabel->move(10, 5);
    m_scoreLabel->resize(185, 28);

    m_livesLabel = new QLabel("Lives: 3", this);
    m_livesLabel->setFont(QFont("Arial", 12, QFont::Bold));
    m_livesLabel->move(200, 5);
    m_livesLabel->resize(95, 28);

    m_pauseBtn = new QPushButton("Pause", this);
    m_pauseBtn->resize(80, 28);
    m_pauseBtn->move(viewW - 192, 5);
    m_pauseBtn->setFocusPolicy(Qt::NoFocus);
    m_pauseBtn->setStyleSheet("background-color: #2b2b5e; color: white;");

    m_restartBtn = new QPushButton("Restart", this);
    m_restartBtn->resize(85, 28);
    m_restartBtn->move(viewW - 105, 5);
    m_restartBtn->setFocusPolicy(Qt::NoFocus);
    m_restartBtn->setStyleSheet("background-color: #2b2b5e; color: white;");

    m_scene = new QGraphicsScene(this);
    m_scene->setBackgroundBrush(Qt::black);

    m_view = new QGraphicsView(m_scene, this);
    m_view->move(0, 38);
    m_view->setFixedSize(viewW, viewH);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    connect(m_pauseBtn, &QPushButton::clicked, this, &GameWidget::togglePause);
    connect(m_restartBtn, &QPushButton::clicked, this, &GameWidget::restartGame);

    initLevel();

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &GameWidget::gameLoop);
    m_timer->start(Config::FPS_MS);
}

GameWidget::~GameWidget() {
    if (m_timer) {
        m_timer->stop();
    }
}

void GameWidget::initLevel() {
    m_enemies.clear();
    m_collectibles.clear();
    m_player = nullptr;

    m_map = {
        "###################",
        "#O.......#.......O#",
        "#.##.###.#.###.##.#",
        "#.................#",
        "#.##.#.#####.#.##.#",
        "#....#...#...#....#",
        "####.### # ###.####",
        "   #.#       #.#   ",
        "####.# ## ## #.####",
        "    .  #   #  .    ",
        "####.# ##### #.####",
        "   #.#       #.#   ",
        "####.# ##### #.####",
        "#........#........#",
        "#.##.###.#.###.##.#",
        "#O.#..... .....#.O#",
        "##.#.#.#####.#.#.##",
        "#....#...#...#....#",
        "#.######.#.######.#",
        "#.................#",
        "###################"
    };

    for (int r = 0; r < Config::ROWS; ++r) {
        for (int c = 0; c < Config::COLS; ++c) {
            char tile = m_map[r][c];
            if (tile == '#') {
                auto* wall = m_scene->addRect(
                    c * Config::TILE_SIZE, r * Config::TILE_SIZE,
                    Config::TILE_SIZE, Config::TILE_SIZE,
                    QPen(QColor(25, 25, 166)), QBrush(QColor(15, 15, 110))
                );
                wall->setZValue(0);
            } else if (tile == '.') {
                auto* dot = new SimpleDot(c, r);
                m_collectibles.push_back(dot);
                m_scene->addItem(dot);
            } else if (tile == 'O') {
                auto* pellet = new PowerPellet(c, r);
                m_collectibles.push_back(pellet);
                m_scene->addItem(pellet);
            }
        }
    }

    m_player = new Player(9, 15);
    m_player->setZValue(2);
    m_scene->addItem(m_player);

    m_enemies.push_back(new ChaserEnemy(9, 9));
    m_enemies.push_back(new AmbusherEnemy(8, 9));
    m_enemies.push_back(new PatrolEnemy(10, 9));
    m_enemies.push_back(new RandomEnemy(9, 8));

    for (Enemy* enemy : m_enemies) {
        enemy->setZValue(2);
        m_scene->addItem(enemy);
    }

    m_startDelayMs = Config::START_DELAY_MS;
    updateHud();
}

void GameWidget::resetPositions() {
    if (m_player) {
        m_player->resetPosition();
        m_player->setNextDirection(Direction::None);
    }
    for (Enemy* enemy : m_enemies) {
        enemy->resetPosition();
    }
    m_startDelayMs = Config::START_DELAY_MS;
}

void GameWidget::togglePause() {
    if (m_isGameOver || !m_timer) return;

    m_isPaused = !m_isPaused;
    if (m_isPaused) {
        m_timer->stop();
        m_pauseBtn->setText("Resume");
    } else {
        m_pauseBtn->setText("Pause");
        m_timer->start(Config::FPS_MS);
        setFocus();
    }
}

void GameWidget::restartGame() {
    m_timer->stop();
    m_scene->clear();
    m_score = 0;
    m_lives = Config::STARTING_LIVES;
    m_isPaused = false;
    m_isGameOver = false;
    m_pauseBtn->setText("Pause");
    initLevel();
    m_timer->start(Config::FPS_MS);
    setFocus();
}

void GameWidget::keyPressEvent(QKeyEvent* event) {
    if (m_isGameOver || m_isPaused || !m_player) {
        QWidget::keyPressEvent(event);
        return;
    }

    switch (event->key()) {
        case Qt::Key_Up:
        case Qt::Key_W:
            m_player->setNextDirection(Direction::Up);
            break;
        case Qt::Key_Down:
        case Qt::Key_S:
            m_player->setNextDirection(Direction::Down);
            break;
        case Qt::Key_Left:
        case Qt::Key_A:
            m_player->setNextDirection(Direction::Left);
            break;
        case Qt::Key_Right:
        case Qt::Key_D:
            m_player->setNextDirection(Direction::Right);
            break;
        default:
            QWidget::keyPressEvent(event);
    }
}

void GameWidget::gameLoop() {
    if (m_isGameOver || m_isPaused || !m_player) return;

    if (m_startDelayMs > 0) {
        m_startDelayMs = std::max(0, m_startDelayMs - Config::FPS_MS);
        updateHud();
        return;
    }

    m_player->updatePowerTimer(Config::FPS_MS);
    m_player->updateMovement(m_map);

    for (Enemy* enemy : m_enemies) {
        enemy->updateBehavior(m_map, m_player);
    }

    checkCollisions();
    updateHud();
}

void GameWidget::checkCollisions() {
    QPointF playerCenter = m_player->pos() + QPointF(Config::TILE_SIZE / 2.0, Config::TILE_SIZE / 2.0);

    for (auto it = m_collectibles.begin(); it != m_collectibles.end(); ) {
        Collectible* item = *it;
        QPointF itemCenter = item->pos() + QPointF(Config::TILE_SIZE / 2.0, Config::TILE_SIZE / 2.0);

        if (QLineF(playerCenter, itemCenter).length() < Config::TILE_SIZE * 0.5) {
            m_score += item->points();
            if (item->grantsPowerUp()) {
                m_player->activatePowerMode();
            }
            m_scene->removeItem(item);
            delete item;
            it = m_collectibles.erase(it);
        } else {
            ++it;
        }
    }

    if (m_collectibles.empty()) {
        endGame("YOU WIN! Score: " + QString::number(m_score));
        return;
    }

    for (Enemy* enemy : m_enemies) {
        QPointF enemyCenter = enemy->pos() + QPointF(Config::TILE_SIZE / 2.0, Config::TILE_SIZE / 2.0);

        if (QLineF(playerCenter, enemyCenter).length() < Config::TILE_SIZE * 0.65) {
            if (m_player->isPoweredUp()) {
                m_score += 200;
                enemy->resetPosition();
            } else {
                --m_lives;
                if (m_lives > 0) {
                    resetPositions();
                } else {
                    endGame("GAME OVER! Score: " + QString::number(m_score));
                }
                return;
            }
        }
    }
}

void GameWidget::updateHud() {
    QString status;
    if (m_startDelayMs > 0) {
        status = " [READY]";
    } else if (m_player && m_player->isPoweredUp()) {
        status = " [POWER MODE!]";
    }

    m_scoreLabel->setText(QString("Score: %1%2").arg(m_score).arg(status));
    m_livesLabel->setText(QString("Lives: %1").arg(m_lives));
}

void GameWidget::endGame(const QString& message) {
    m_isGameOver = true;
    m_timer->stop();

    auto* banner = m_scene->addText(message, QFont("Arial", 20, QFont::Bold));
    banner->setDefaultTextColor(Qt::yellow);
    banner->setZValue(10);
    QRectF bRect = banner->boundingRect();
    banner->setPos((m_view->width() - bRect.width()) / 2.0,
                   (Config::ROWS * Config::TILE_SIZE - bRect.height()) / 2.0);
}
