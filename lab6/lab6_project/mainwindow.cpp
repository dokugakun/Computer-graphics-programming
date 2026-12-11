#include "mainwindow.h"
#include "viewportwidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    onGenerateClicked();
}

void MainWindow::buildUi()
{
    setWindowTitle("ЛР №6 — 3D-генератор детали, буква «С», Z-буфер и преобразования");
    resize(1360, 840);

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *rootLayout = new QHBoxLayout(central);

    // ===== Левая прокручиваемая панель управления =====
    auto *scrollArea = new QScrollArea(central);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFixedWidth(365);

    auto *panel = new QWidget(scrollArea);
    auto *pLayout = new QVBoxLayout(panel);

    auto makeDbl = [panel](double minV, double maxV, double defV, double step = 5.0, int dec = 1) {
        auto *sp = new QDoubleSpinBox(panel);
        sp->setRange(minV, maxV);
        sp->setSingleStep(step);
        sp->setDecimals(dec);
        sp->setValue(defV);
        return sp;
    };

    auto makeTripleRow = [](QDoubleSpinBox *a, QDoubleSpinBox *b, QDoubleSpinBox *c) {
        auto *w = new QWidget();
        auto *l = new QHBoxLayout(w);
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(3);
        l->addWidget(a); l->addWidget(b); l->addWidget(c);
        return w;
    };

    // 1. Генератор геометрии
    auto *genGroup = new QGroupBox("1. Генерация 3D-объекта", panel);
    auto *genLayout = new QVBoxLayout(genGroup);
    m_objCombo = new QComboBox(genGroup);
    m_objCombo->addItems({
        "Процедурная деталь (фланец с закруткой)",
        "3D Буква «С» (Спесивцев)"
    });
    genLayout->addWidget(m_objCombo);

    auto *seedRow = new QHBoxLayout();
    seedRow->addWidget(new QLabel("Seed:", genGroup));
    m_seedSpin = new QSpinBox(genGroup);
    m_seedSpin->setRange(1, 999999);
    m_seedSpin->setValue(101);
    m_genBtn = new QPushButton("Сгенерировать", genGroup);
    seedRow->addWidget(m_seedSpin);
    seedRow->addWidget(m_genBtn);
    genLayout->addLayout(seedRow);

    m_paramsLabel = new QLabel(genGroup);
    m_paramsLabel->setWordWrap(true);
    m_paramsLabel->setStyleSheet("font-size: 11px; color: #333;");
    genLayout->addWidget(m_paramsLabel);
    pLayout->addWidget(genGroup);

    // 2. Визуализация и освещение
    auto *visGroup = new QGroupBox("2. Рендеринг и свет (Ламберт)", panel);
    auto *visForm = new QFormLayout(visGroup);
    m_renderModeCombo = new QComboBox(visGroup);
    m_renderModeCombo->addItems({
        "Твердое тело (Z-буфер + Ламберт)",
        "Каркас (Wireframe)"
    });
    m_bfcCheck = new QCheckBox("Back-Face Culling", visGroup);
    m_bfcCheck->setChecked(true);
    m_wireOverlayCheck = new QCheckBox("Показать ребра поверх Z-буфера", visGroup);

    m_lx = makeDbl(-800, 800, 220, 20, 0);
    m_ly = makeDbl(-800, 800, 220, 20, 0);
    m_lz = makeDbl(-800, 800, 260, 20, 0);

    visForm->addRow("Режим:", m_renderModeCombo);
    visForm->addRow(m_bfcCheck);
    visForm->addRow(m_wireOverlayCheck);
    visForm->addRow("Свет (X,Y,Z):", makeTripleRow(m_lx, m_ly, m_lz));
    pLayout->addWidget(visGroup);

    // 3. Преобразования 3D
    auto *trGroup = new QGroupBox("3. Аффинные преобразования", panel);
    auto *trForm = new QFormLayout(trGroup);

    m_tx = makeDbl(-300, 300, 0, 10, 1);
    m_ty = makeDbl(-300, 300, 0, 10, 1);
    m_tz = makeDbl(-300, 300, 0, 10, 1);

    m_sx = makeDbl(-5, 5, 1.0, 0.25, 2);
    m_sy = makeDbl(-5, 5, 1.0, 0.25, 2);
    m_sz = makeDbl(-5, 5, 1.0, 0.25, 2);

    m_rx = makeDbl(-360, 360, 0, 10, 1);
    m_ry = makeDbl(-360, 360, 0, 10, 1);
    m_rz = makeDbl(-360, 360, 0, 10, 1);

    m_p1x = makeDbl(-200, 200, 30, 10, 1);
    m_p1y = makeDbl(-200, 200, -40, 10, 1);
    m_p1z = makeDbl(-200, 200, 0, 10, 1);

    m_p2x = makeDbl(-200, 200, 30, 10, 1);
    m_p2y = makeDbl(-200, 200, 80, 10, 1);
    m_p2z = makeDbl(-200, 200, 60, 10, 1);

    m_arbAngle = makeDbl(-360, 360, 0, 10, 1);

    trForm->addRow("Перенос (dX,Y,Z):", makeTripleRow(m_tx, m_ty, m_tz));
    trForm->addRow("Масштаб (Sx,y,z):", makeTripleRow(m_sx, m_sy, m_sz));
    trForm->addRow("Поворот Ox,Oy,Oz:", makeTripleRow(m_rx, m_ry, m_rz));
    trForm->addRow("Ось P1 (x,y,z):", makeTripleRow(m_p1x, m_p1y, m_p1z));
    trForm->addRow("Ось P2 (x,y,z):", makeTripleRow(m_p2x, m_p2y, m_p2z));
    trForm->addRow("Угол вокруг P1P2:", m_arbAngle);

    m_resetBtn = new QPushButton("Сброс преобразований (E)", trGroup);
    trForm->addRow(m_resetBtn);
    pLayout->addWidget(trGroup);

    // 4. Самодиагностика (Эйлер-Пуанкаре, центр масс, площадь)
    auto *diagGroup = new QGroupBox("4. Топология и чексумма", panel);
    auto *diagLayout = new QVBoxLayout(diagGroup);
    m_diagLabel = new QLabel(diagGroup);
    m_diagLabel->setWordWrap(true);
    m_diagLabel->setStyleSheet("font-family: Consolas, monospace; font-size: 11px;");
    diagLayout->addWidget(m_diagLabel);
    pLayout->addWidget(diagGroup);

    // 5. Итоговая матрица преобразования 4x4
    auto *matGroup = new QGroupBox("5. Итоговая матрица моделирования 4x4", panel);
    auto *matLayout = new QVBoxLayout(matGroup);
    m_matrixTable = new QTableWidget(4, 4, matGroup);
    m_matrixTable->horizontalHeader()->setVisible(false);
    m_matrixTable->verticalHeader()->setVisible(false);
    m_matrixTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_matrixTable->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_matrixTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_matrixTable->setFixedHeight(112);
    for (int r = 0; r < 4; ++r)
    {
        for (int c = 0; c < 4; ++c)
        {
            auto *item = new QTableWidgetItem("0.00");
            item->setTextAlignment(Qt::AlignCenter);
            m_matrixTable->setItem(r, c, item);
        }
    }
    matLayout->addWidget(m_matrixTable);
    pLayout->addWidget(matGroup);

    pLayout->addStretch(1);
    scrollArea->setWidget(panel);

    // ===== Правая область: 4 синхронных окна просмотра (2x2) =====
    auto *viewsGrid = new QGridLayout();
    viewsGrid->setSpacing(4);
    m_viewPersp = new ViewportWidget(ViewportWidget::Perspective, central);
    m_viewXY    = new ViewportWidget(ViewportWidget::OrthoXY, central);
    m_viewXZ    = new ViewportWidget(ViewportWidget::OrthoXZ, central);
    m_viewYZ    = new ViewportWidget(ViewportWidget::OrthoYZ, central);

    viewsGrid->addWidget(m_viewPersp, 0, 0);
    viewsGrid->addWidget(m_viewXY,    0, 1);
    viewsGrid->addWidget(m_viewXZ,    1, 0);
    viewsGrid->addWidget(m_viewYZ,    1, 1);

    rootLayout->addWidget(scrollArea);
    rootLayout->addLayout(viewsGrid, 1);

    // Подключение сигналов
    connect(m_genBtn, &QPushButton::clicked, this, &MainWindow::onGenerateClicked);
    connect(m_objCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onObjectTypeChanged);
    connect(m_renderModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onTransformChanged);
    connect(m_bfcCheck, &QCheckBox::toggled, this, &MainWindow::onTransformChanged);
    connect(m_wireOverlayCheck, &QCheckBox::toggled, this, &MainWindow::onTransformChanged);
    connect(m_resetBtn, &QPushButton::clicked, this, &MainWindow::onResetTransformsClicked);

    QDoubleSpinBox *allSpins[] = {
        m_tx, m_ty, m_tz, m_sx, m_sy, m_sz, m_rx, m_ry, m_rz,
        m_p1x, m_p1y, m_p1z, m_p2x, m_p2y, m_p2z, m_arbAngle,
        m_lx, m_ly, m_lz
    };
    for (auto *sp : allSpins)
    {
        connect(sp, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onTransformChanged);
    }
}

void MainWindow::onObjectTypeChanged(int)
{
    onGenerateClicked();
}

void MainWindow::onGenerateClicked()
{
    if (m_objCombo->currentIndex() == 0)
    {
        m_mesh = Mesh3D::generateTwistedGear(m_seedSpin->value(), m_gearParams);
        m_paramsLabel->setText(QString(
                                   "N=%1 зубьев | M=%2 углов отверстия\n"
                                   "R_out=%3, R_in=%4, r_hole=%5\n"
                                   "Сдвиг=(%6, %7) | H=%8 | twist=%9° | taper=%10")
                                   .arg(m_gearParams.N).arg(m_gearParams.M)
                                   .arg(m_gearParams.rOut, 0, 'f', 1)
                                   .arg(m_gearParams.rIn, 0, 'f', 1)
                                   .arg(m_gearParams.rHole, 0, 'f', 1)
                                   .arg(m_gearParams.dx, 0, 'f', 1).arg(m_gearParams.dy, 0, 'f', 1)
                                   .arg(m_gearParams.H, 0, 'f', 1)
                                   .arg(m_gearParams.alphaTwistDeg, 0, 'f', 1)
                                   .arg(m_gearParams.kTaper, 0, 'f', 2));
    }
    else
    {
        m_mesh = Mesh3D::generateLetterC();
        m_paramsLabel->setText("3D-экструзия первой буквы фамилии «С» (индексная замкнутая сетка, g = 0)");
    }
    updateAllViews();
}

void MainWindow::onTransformChanged()
{
    updateAllViews();
}

void MainWindow::onResetTransformsClicked()
{
    QDoubleSpinBox *zeros[] = { m_tx, m_ty, m_tz, m_rx, m_ry, m_rz, m_arbAngle };
    for (auto *sp : zeros) { sp->blockSignals(true); sp->setValue(0.0); sp->blockSignals(false); }

    QDoubleSpinBox *ones[] = { m_sx, m_sy, m_sz };
    for (auto *sp : ones) { sp->blockSignals(true); sp->setValue(1.0); sp->blockSignals(false); }

    m_viewPersp->resetCamera();
    updateAllViews();
}

Math3D::Mat4 MainWindow::buildModelMatrix() const
{
    using namespace Math3D;
    // Цепочка преобразований: M = M_arb * T * Rz * Ry * Rx * S
    Mat4 S = Mat4::scaling(m_sx->value(), m_sy->value(), m_sz->value());
    Mat4 Rx = Mat4::rotationX(m_rx->value());
    Mat4 Ry = Mat4::rotationY(m_ry->value());
    Mat4 Rz = Mat4::rotationZ(m_rz->value());
    Mat4 T = Mat4::translation(m_tx->value(), m_ty->value(), m_tz->value());
    Mat4 Marb = Mat4::rotationAroundAxis(
        {m_p1x->value(), m_p1y->value(), m_p1z->value()},
        {m_p2x->value(), m_p2y->value(), m_p2z->value()},
        m_arbAngle->value());

    return Marb * T * Rz * Ry * Rx * S;
}

void MainWindow::updateMatrixTable(const Math3D::Mat4 &M)
{
    for (int r = 0; r < 4; ++r)
    {
        for (int c = 0; c < 4; ++c)
        {
            double val = (std::abs(M.m[r][c]) < 1e-6) ? 0.0 : M.m[r][c];
            m_matrixTable->item(r, c)->setText(QString::number(val, 'f', 2));
        }
    }
}

void MainWindow::updateAllViews()
{
    Math3D::Mat4 M = buildModelMatrix();
    updateMatrixTable(M);

    MeshDiagnostics d = m_mesh.computeDiagnostics(M);
    int expectedEuler = 2 - 2 * d.expectedGenus;
    QString status = (d.euler == expectedEuler) ? "OK" : "ОШИБКА";

    m_diagLabel->setText(QString(
                             "V = %1 | E = %2 | F = %3\n"
                             "Эйлер-Пуанкаре: V - E + F = %4 (g=%5, %6)\n"
                             "Центр масс: (%7, %8, %9)\n"
                             "Площадь поверхности: %10")
                             .arg(d.V).arg(d.E).arg(d.F)
                             .arg(d.euler).arg(d.expectedGenus).arg(status)
                             .arg(d.centerOfMass.x, 0, 'f', 2)
                             .arg(d.centerOfMass.y, 0, 'f', 2)
                             .arg(d.centerOfMass.z, 0, 'f', 2)
                             .arg(d.surfaceArea, 0, 'f', 1));

    Math3D::Vec3 p1{m_p1x->value(), m_p1y->value(), m_p1z->value()};
    Math3D::Vec3 p2{m_p2x->value(), m_p2y->value(), m_p2z->value()};
    Math3D::Vec3 light{m_lx->value(), m_ly->value(), m_lz->value()};
    bool solid = (m_renderModeCombo->currentIndex() == 0);
    bool bfc = m_bfcCheck->isChecked();
    bool wire = m_wireOverlayCheck->isChecked();

    m_viewPersp->setScene(&m_mesh, M, p1, p2, light, solid, bfc, wire);
    m_viewXY->setScene(&m_mesh, M, p1, p2, light, solid, bfc, wire);
    m_viewXZ->setScene(&m_mesh, M, p1, p2, light, solid, bfc, wire);
    m_viewYZ->setScene(&m_mesh, M, p1, p2, light, solid, bfc, wire);
}