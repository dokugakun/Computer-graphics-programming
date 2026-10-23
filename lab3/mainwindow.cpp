#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QElapsedTimer>
#include <QScrollArea>
#include <cmath>
#include <random>


HistogramWidget::HistogramWidget(const QString& title, QWidget* parent)
    : QWidget(parent), m_title(title) {
    setMinimumSize(280, 160);
}

void HistogramWidget::setHistogram(const HistogramData& data) {
    m_data = data;
    m_hasData = true;
    update();
}

void HistogramWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(30, 30, 35));

    int margin = 24;
    QRect plotRect = rect().adjusted(margin, margin, -10, -margin);

    p.setPen(QColor(180, 180, 180));
    p.drawText(margin, 16, m_title);
    p.drawRect(plotRect);

    if (!m_hasData || m_data.maxCount <= 0) return;

    auto drawCurve = [&](const std::array<int, 256>& arr, const QColor& color, int width) {
        QPainterPath path;
        for (int i = 0; i < 256; ++i) {
            double x = plotRect.left() + (i / 255.0) * plotRect.width();
            double norm = static_cast<double>(arr[i]) / m_data.maxCount;
            double y = plotRect.bottom() - norm * plotRect.height();
            if (i == 0) path.moveTo(x, y);
            else path.lineTo(x, y);
        }
        p.setPen(QPen(color, width));
        p.drawPath(path);
    };

    drawCurve(m_data.r, QColor(255, 70, 70, 180), 1);
    drawCurve(m_data.g, QColor(70, 255, 70, 180), 1);
    drawCurve(m_data.b, QColor(80, 140, 255, 180), 1);
    drawCurve(m_data.lum, QColor(255, 255, 255, 230), 2);
}


MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUi();
    setWindowTitle("Лабораторная работа №3 — Вариант 3");
    resize(1280, 820);

    onGenerateTestImage();
}

void MainWindow::setupUi() {
    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);

    QVBoxLayout* ctrlLayout = new QVBoxLayout();
    ctrlLayout->setSpacing(10);

    QGroupBox* fileGroup = new QGroupBox("1. Источник изображения");
    QVBoxLayout* fileLayout = new QVBoxLayout(fileGroup);

    QPushButton* btnLoad = new QPushButton("Загрузить свой файл...");
    QPushButton* btnSave = new QPushButton("Сохранить результат...");
    connect(btnLoad, &QPushButton::clicked, this, &MainWindow::onLoadImage);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSaveImage);

    m_testPresetCombo = new QComboBox();
    m_testPresetCombo->addItem("Малоконтрастное цветное (узкая гистограмма)");
    m_testPresetCombo->addItem("Размытые фигуры и текст (тест ВЧ-резкости)");
    m_testPresetCombo->addItem("Неравномерное освещение (тест для CLAHE)");
    QPushButton* btnGen = new QPushButton("Сгенерировать тестовое изображение");
    connect(btnGen, &QPushButton::clicked, this, &MainWindow::onGenerateTestImage);

    fileLayout->addWidget(btnLoad);
    fileLayout->addWidget(btnSave);
    fileLayout->addSpacing(6);
    fileLayout->addWidget(new QLabel("Тестовые изображения:"));
    fileLayout->addWidget(m_testPresetCombo);
    fileLayout->addWidget(btnGen);
    ctrlLayout->addWidget(fileGroup);

    QGroupBox* methodGroup = new QGroupBox("2. Метод обработки");
    QVBoxLayout* methodLayout = new QVBoxLayout(methodGroup);

    m_methodCombo = new QComboBox();
    m_methodCombo->addItem("1. Линейное контрастирование");
    m_methodCombo->addItem("2. Эквализация гистограммы (RGB - 3 канала)");
    m_methodCombo->addItem("3. Эквализация гистограммы (HSV - только яркость V)");
    m_methodCombo->addItem("4. Адаптивная эквализация CLAHE (Продвинутый)");
    m_methodCombo->addItem("5. ВЧ-фильтр: Лапласиан (4 соседа)");
    m_methodCombo->addItem("6. ВЧ-фильтр: Лапласиан (8 соседей)");
    m_methodCombo->addItem("7. ВЧ-фильтр: Нерезкое маскирование (Разделяемый Гаусс)");
    connect(m_methodCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onMethodChanged);

    m_paddingCombo = new QComboBox();
    m_paddingCombo->addItem("Дублирование краев (Clamp)");
    m_paddingCombo->addItem("Зеркальное отражение (Reflect)");

    methodLayout->addWidget(new QLabel("Алгоритм:"));
    methodLayout->addWidget(m_methodCombo);
    methodLayout->addWidget(new QLabel("Обработка краев (Edge Padding):"));
    methodLayout->addWidget(m_paddingCombo);
    ctrlLayout->addWidget(methodGroup);

    QGroupBox* paramGroup = new QGroupBox("3. Параметры алгоритма");
    QGridLayout* paramLayout = new QGridLayout(paramGroup);

    m_strengthSpin = new QDoubleSpinBox();
    m_strengthSpin->setRange(0.1, 10.0);
    m_strengthSpin->setSingleStep(0.2);
    m_strengthSpin->setValue(1.5);

    m_radiusSpin = new QSpinBox();
    m_radiusSpin->setRange(1, 25);
    m_radiusSpin->setValue(5);

    m_sigmaSpin = new QDoubleSpinBox();
    m_sigmaSpin->setRange(0.1, 15.0);
    m_sigmaSpin->setSingleStep(0.5);
    m_sigmaSpin->setValue(2.0);

    paramLayout->addWidget(new QLabel("Сила / Clip Limit:"), 0, 0);
    paramLayout->addWidget(m_strengthSpin, 0, 1);
    paramLayout->addWidget(new QLabel("Радиус / Сетка CLAHE:"), 1, 0);
    paramLayout->addWidget(m_radiusSpin, 1, 1);
    paramLayout->addWidget(new QLabel("Сигма Гаусса:"), 2, 0);
    paramLayout->addWidget(m_sigmaSpin, 2, 1);
    ctrlLayout->addWidget(paramGroup);

    QPushButton* btnApply = new QPushButton("Применить фильтр");
    btnApply->setMinimumHeight(40);
    btnApply->setStyleSheet("font-weight: bold; background-color: #2b579a; color: white;");
    QPushButton* btnReset = new QPushButton("Сбросить к оригиналу");
    connect(btnApply, &QPushButton::clicked, this, &MainWindow::onApplyProcessing);
    connect(btnReset, &QPushButton::clicked, this, &MainWindow::onResetImage);

    ctrlLayout->addWidget(btnApply);
    ctrlLayout->addWidget(btnReset);

    m_infoLabel = new QLabel("Готово к работе.");
    m_infoLabel->setWordWrap(true);
    ctrlLayout->addWidget(m_infoLabel);
    ctrlLayout->addStretch();

    QGridLayout* viewLayout = new QGridLayout();

    m_origImageLabel = new QLabel();
    m_origImageLabel->setAlignment(Qt::AlignCenter);
    m_origImageLabel->setMinimumSize(400, 320);
    m_origImageLabel->setStyleSheet("border: 1px solid #555; background: #222;");

    m_procImageLabel = new QLabel();
    m_procImageLabel->setAlignment(Qt::AlignCenter);
    m_procImageLabel->setMinimumSize(400, 320);
    m_procImageLabel->setStyleSheet("border: 1px solid #555; background: #222;");

    m_origHistWidget = new HistogramWidget("Гистограмма ДО (R, G, B, Белый = Яркость)");
    m_procHistWidget = new HistogramWidget("Гистограмма ПОСЛЕ (R, G, B, Белый = Яркость)");

    viewLayout->addWidget(new QLabel("<b>Исходное изображение (ДО):</b>"), 0, 0);
    viewLayout->addWidget(new QLabel("<b>Результат обработки (ПОСЛЕ):</b>"), 0, 1);
    viewLayout->addWidget(m_origImageLabel, 1, 0);
    viewLayout->addWidget(m_procImageLabel, 1, 1);
    viewLayout->addWidget(m_origHistWidget, 2, 0);
    viewLayout->addWidget(m_procHistWidget, 2, 1);
    viewLayout->setRowStretch(1, 3);
    viewLayout->setRowStretch(2, 1);

    QWidget* leftWidget = new QWidget();
    leftWidget->setLayout(ctrlLayout);
    leftWidget->setFixedWidth(340);

    mainLayout->addWidget(leftWidget);
    mainLayout->addLayout(viewLayout, 1);

    onMethodChanged(0);
}

void MainWindow::onMethodChanged(int index) {
    bool isCLAHE = (index == 3);
    bool isLaplace = (index == 4 || index == 5);
    bool isUnsharp = (index == 6);

    m_paddingCombo->setEnabled(isLaplace || isUnsharp);
    m_strengthSpin->setEnabled(isCLAHE || isLaplace || isUnsharp);
    m_radiusSpin->setEnabled(isCLAHE || isUnsharp);
    m_sigmaSpin->setEnabled(isUnsharp);

    if (isCLAHE) {
        m_strengthSpin->setValue(2.5);
        m_radiusSpin->setValue(8);
    } else if (isLaplace) {
        m_strengthSpin->setValue(1.0);
    } else if (isUnsharp) {
        m_strengthSpin->setValue(2.0);
        m_radiusSpin->setValue(4);
        m_sigmaSpin->setValue(2.0);
    }
}

void MainWindow::onLoadImage() {
    QString path = QFileDialog::getOpenFileName(this, "Выберите изображение", "", "Images (*.png *.jpg *.jpeg *.bmp)");
    if (path.isEmpty()) return;

    QImage img(path);
    if (img.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось загрузить изображение.");
        return;
    }

    m_originalBuf = ImageBuffer::fromQImage(img);
    m_processedBuf = m_originalBuf;
    updateViews();
}

void MainWindow::onSaveImage() {
    if (m_processedBuf.isEmpty()) return;
    QString path = QFileDialog::getSaveFileName(this, "Сохранить изображение", "result.png", "PNG (*.png);;JPEG (*.jpg)");
    if (!path.isEmpty()) {
        m_processedBuf.toQImage().save(path);
    }
}

void MainWindow::onResetImage() {
    m_processedBuf = m_originalBuf;
    updateViews();
}

void MainWindow::onGenerateTestImage() {
    int preset = m_testPresetCombo->currentIndex();
    int w = 512, h = 384;
    QImage img(w, h, QImage::Format_RGB888);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);

    if (preset == 0) {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                int r = 100 + static_cast<int>(45.0 * x / w);
                int g = 95  + static_cast<int>(45.0 * y / h);
                int b = 110 + static_cast<int>(25.0 * std::sin(x * 0.04) * std::cos(y * 0.04));
                img.setPixelColor(x, y, QColor(r, g, b));
            }
        }
        p.setBrush(QColor(145, 110, 105));
        p.setPen(QColor(155, 150, 140));
        p.drawEllipse(80, 70, 160, 160);
        p.setBrush(QColor(105, 140, 120));
        p.drawRect(280, 90, 160, 140);
        p.setFont(QFont("Arial", 22, QFont::Bold));
        p.drawText(90, 310, "НИЗКИЙ КОНТРАСТ");
    } else if (preset == 1) {
        img.fill(QColor(40, 45, 55));
        p.setPen(QPen(QColor(220, 220, 230), 3));
        p.setBrush(QColor(180, 70, 70));
        p.drawRect(50, 50, 160, 120);
        p.setBrush(QColor(70, 160, 90));
        p.drawEllipse(260, 50, 160, 160);

        for (int y = 220; y < 340; y += 20) {
            for (int x = 50; x < 250; x += 20) {
                bool white = ((x / 20 + y / 20) % 2 == 0);
                p.fillRect(x, y, 20, 20, white ? QColor(210, 210, 210) : QColor(60, 60, 60));
            }
        }
        p.setPen(Qt::white);
        p.setFont(QFont("Arial", 20, QFont::Bold));
        p.drawText(270, 270, "ТЕСТ РЕЗКОСТИ");
        p.setFont(QFont("Arial", 14));
        p.drawText(270, 310, "Мелкие детали и контуры");
        p.end();

        ImageBuffer temp = ImageBuffer::fromQImage(img);
        m_originalBuf = ImageProcessor::gaussianBlurSeparable(temp, PaddingMode::Reflect, 4, 2.2);
        m_processedBuf = m_originalBuf;
        updateViews();
        return;
    } else {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                double light = (x < w / 2) ? 0.22 : 0.85;
                int detail = static_cast<int>(35.0 * (std::sin(x * 0.12) + std::cos(y * 0.12)));
                int baseR = std::clamp(static_cast<int>(light * 220 + detail), 5, 250);
                int baseG = std::clamp(static_cast<int>(light * 190 + detail), 5, 250);
                int baseB = std::clamp(static_cast<int>(light * 150 + detail), 5, 250);
                img.setPixelColor(x, y, QColor(baseR, baseG, baseB));
            }
        }
    }
    p.end();

    m_originalBuf = ImageBuffer::fromQImage(img);
    m_processedBuf = m_originalBuf;
    updateViews();
}

void MainWindow::onApplyProcessing() {
    if (m_originalBuf.isEmpty()) return;

    int method = m_methodCombo->currentIndex();
    PaddingMode padMode = (m_paddingCombo->currentIndex() == 0) ? PaddingMode::Clamp : PaddingMode::Reflect;

    double strength = m_strengthSpin->value();
    int radius = m_radiusSpin->value();
    double sigma = m_sigmaSpin->value();

    QElapsedTimer timer;
    timer.start();

    switch (method) {
    case 0:
        m_processedBuf = ImageProcessor::linearContrast(m_originalBuf);
        break;
    case 1:
        m_processedBuf = ImageProcessor::equalizeHistogramRGB(m_originalBuf);
        break;
    case 2:
        m_processedBuf = ImageProcessor::equalizeHistogramHSV(m_originalBuf);
        break;
    case 3:
        m_processedBuf = ImageProcessor::applyCLAHE(m_originalBuf, radius, strength);
        break;
    case 4:
        m_processedBuf = ImageProcessor::sharpenLaplacian(m_originalBuf, padMode, false, strength);
        break;
    case 5:
        m_processedBuf = ImageProcessor::sharpenLaplacian(m_originalBuf, padMode, true, strength);
        break;
    case 6:
        m_processedBuf = ImageProcessor::unsharpMasking(m_originalBuf, padMode, radius, sigma, strength);
        break;
    }

    qint64 elapsedMs = timer.elapsed();
    m_infoLabel->setText(QString("Выполнено за: <b>%1 мс</b>").arg(elapsedMs));

    updateViews();
}

void MainWindow::updateViews() {
    if (m_originalBuf.isEmpty()) return;

    QImage origImg = m_originalBuf.toQImage();
    QImage procImg = m_processedBuf.toQImage();

    m_origImageLabel->setPixmap(QPixmap::fromImage(origImg).scaled(
        m_origImageLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_procImageLabel->setPixmap(QPixmap::fromImage(procImg).scaled(
        m_procImageLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

    m_origHistWidget->setHistogram(ImageProcessor::computeHistogram(m_originalBuf));
    m_procHistWidget->setHistogram(ImageProcessor::computeHistogram(m_processedBuf));
}