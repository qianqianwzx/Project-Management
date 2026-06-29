#include "MainWindow.h"
#include "OnnxRuntimeDetector.h"

#include <QAbstractItemView>
#include <QBoxLayout>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QInputDialog>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextCursor>
#include <QTextEdit>

namespace {

QString appStyleSheet()
{
    return QStringLiteral(R"(
QMainWindow {
    background: #0f1720;
}
QWidget {
    color: #e8edf3;
    font-size: 13px;
}
QTabWidget::pane {
    border: none;
    margin-top: 12px;
}
QTabBar::tab {
    background: #16202c;
    color: #96a9bd;
    border: 1px solid #223346;
    border-radius: 12px;
    padding: 10px 18px;
    margin-right: 8px;
    min-width: 120px;
    font-weight: 600;
}
QTabBar::tab:selected {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #ffcf70, stop:1 #ff9f45);
    color: #111827;
    border-color: #ffcf70;
}
QTabBar::tab:hover:!selected {
    border-color: #3f5970;
    color: #d8e3ef;
}
QFrame#heroCard {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #182737, stop:0.55 #1d3143, stop:1 #294760);
    border: 1px solid #39556f;
    border-radius: 22px;
}
QLabel#heroEyebrow {
    color: #ffcf70;
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 0.12em;
}
QLabel#heroTitle {
    color: #f8fbff;
    font-size: 24px;
    font-weight: 700;
}
QLabel#heroDescription {
    color: #b6c5d5;
    font-size: 13px;
}
QGroupBox#panel {
    background: #131d28;
    border: 1px solid #243648;
    border-radius: 14px;
    margin-top: 12px;
    padding: 12px;
}
QGroupBox#panel::title {
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 6px;
    background: #131d28;
    color: #f2f7fb;
    font-weight: 700;
}
QScrollArea {
    border: none;
    background: #0f1720;
}
QScrollArea > QWidget > QWidget {
    background: #0f1720;
}
QWidget#scrollViewport {
    background: #0f1720;
}
QWidget#scrollContent {
    background: #0f1720;
}
QLabel[muted='true'] {
    color: #91a3b5;
}
QLineEdit,
QSpinBox,
QDoubleSpinBox,
QComboBox,
QListWidget,
QTableWidget,
QTextEdit {
    background: #0c141d;
    color: #f4f8fc;
    border: 1px solid #243445;
    border-radius: 10px;
    padding: 6px 8px;
    selection-background-color: #1a8f88;
    selection-color: #f7fbff;
}
QLineEdit::placeholder,
QTextEdit[placeholderText] {
    color: #9db1c4;
}
QSpinBox,
QDoubleSpinBox,
QComboBox {
    padding-right: 28px;
}
QAbstractItemView {
    background: #0c141d;
    color: #edf4fb;
    border: 1px solid #243445;
    alternate-background-color: #101924;
    selection-background-color: #2a4f73;
    selection-color: #ffffff;
}
QComboBox QAbstractItemView {
    background: #0c141d;
    color: #edf4fb;
    selection-background-color: #2a4f73;
    selection-color: #ffffff;
}
QListWidget::item,
QTableWidget::item {
    color: #edf4fb;
    background: transparent;
}
QListWidget::item:selected,
QTableWidget::item:selected,
QAbstractItemView::item:selected {
    background: #2a4f73;
    color: #ffffff;
}
QListWidget::item:hover,
QTableWidget::item:hover,
QAbstractItemView::item:hover {
    background: #182433;
    color: #ffffff;
}
QLineEdit:focus,
QSpinBox:focus,
QDoubleSpinBox:focus,
QComboBox:focus,
QListWidget:focus,
QTableWidget:focus,
QTextEdit:focus {
    border-color: #ffb14a;
}
QSpinBox:focus::up-button,
QSpinBox:focus::down-button,
QDoubleSpinBox:focus::up-button,
QDoubleSpinBox:focus::down-button,
QComboBox:focus::drop-down {
    background: #4d6f8f;
    border-left: 1px solid #ffb14a;
}
QLineEdit,
QSpinBox,
QDoubleSpinBox,
QComboBox {
    min-height: 34px;
}
QPushButton {
    background: #1c2836;
    color: #edf4fb;
    border: 1px solid #314658;
    border-radius: 10px;
    padding: 8px 14px;
    min-height: 34px;
    font-weight: 600;
}
QComboBox::drop-down,
QSpinBox::up-button,
QSpinBox::down-button,
QDoubleSpinBox::up-button,
QDoubleSpinBox::down-button {
    width: 24px;
    border-left: 1px solid #5d7f9f;
    background: #3b5873;
}
QSpinBox::up-button:hover,
QSpinBox::down-button:hover,
QDoubleSpinBox::up-button:hover,
QDoubleSpinBox::down-button:hover,
QComboBox::drop-down:hover {
    background: #4c7194;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    border-top-right-radius: 10px;
    border-bottom-right-radius: 10px;
}
QSpinBox::up-button,
QDoubleSpinBox::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    border-top-right-radius: 10px;
    border-bottom: 1px solid #40617d;
}
QSpinBox::down-button,
QDoubleSpinBox::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    border-bottom-right-radius: 10px;
}
QComboBox::down-arrow {
    width: 12px;
    height: 12px;
}
QSpinBox::up-arrow,
QDoubleSpinBox::up-arrow {
    width: 10px;
    height: 10px;
}
QSpinBox::down-arrow,
QDoubleSpinBox::down-arrow {
    width: 10px;
    height: 10px;
}
QPushButton:hover {
    border-color: #4f6c84;
    background: #223243;
}
QPushButton:pressed {
    background: #16222f;
}
QPushButton[tone='primary'] {
    background: #ffb14a;
    color: #111827;
    border-color: #ffc56e;
}
QPushButton[tone='primary']:hover {
    background: #ffc261;
}
QPushButton[tone='danger'] {
    background: #3a1f28;
    color: #ffdbe0;
    border-color: #7a394a;
}
QPushButton[tone='danger']:hover {
    background: #492733;
}
QTextEdit#console {
    background: #091019;
    color: #d6e1ec;
    border-color: #203444;
    font-family: Consolas, 'Cascadia Mono', monospace;
}
QLabel#previewSurface {
    background: #0a1118;
    border: 1px solid #223547;
    border-radius: 18px;
    color: #8094a8;
}
QHeaderView::section {
    background: #172330;
    color: #e7eef5;
    border: none;
    padding: 9px 8px;
    font-weight: 700;
}
QStatusBar {
    background: #131d28;
    color: #dce6f1;
    border-top: 1px solid #243648;
}
QStatusBar::item {
    border: none;
}
QSizeGrip {
    background: #ffb14a;
    border: 1px solid #ffd38c;
    border-top-left-radius: 8px;
    margin: 2px;
    min-width: 18px;
    min-height: 18px;
}
QSizeGrip:hover {
    background: #ffc261;
}
QTableCornerButton::section {
    background: #172330;
    border: none;
}
QSplitter::handle {
    background: #4b6782;
    border-radius: 4px;
}
QSplitter::handle:hover {
    background: #ffb14a;
}
QSplitter::handle:horizontal {
    width: 8px;
    margin: 0 4px;
}
QSplitter::handle:vertical {
    height: 8px;
    margin: 4px 0;
}
QScrollBar:vertical {
    background: #0f1720;
    width: 12px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background: #314557;
    border-radius: 6px;
    min-height: 28px;
}
QScrollBar:horizontal {
    background: #0f1720;
    height: 12px;
    margin: 2px;
}
QScrollBar::handle:horizontal {
    background: #314557;
    border-radius: 6px;
    min-width: 28px;
}
QScrollBar::add-line,
QScrollBar::sub-line {
    width: 0;
    height: 0;
}
)");
}

QPushButton *button(const QString &text, const char *tone = "default")
{
    auto *b = new QPushButton(text);
    b->setCursor(Qt::PointingHandCursor);
    b->setProperty("tone", tone);
    b->setMinimumWidth(92);
    return b;
}

QPushButton *compactButton(const QString &text, const char *tone = "default")
{
    auto *b = button(text, tone);
    b->setMinimumWidth(0);
    b->setMinimumHeight(30);
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return b;
}

QLineEdit *pathEdit(const QString &text = {})
{
    auto *edit = new QLineEdit(text);
    edit->setMinimumWidth(0);
    edit->setClearButtonEnabled(true);
    return edit;
}

QLabel *mutedLabel(const QString &text = {})
{
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    label->setProperty("muted", true);
    return label;
}

QGroupBox *panelBox(const QString &title)
{
    auto *box = new QGroupBox(title);
    box->setObjectName("panel");
    return box;
}

QWidget *pathRow(QLineEdit *edit, QPushButton *browse)
{
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(edit, 1);
    browse->setFixedWidth(92);
    layout->addWidget(browse);
    return row;
}

QTextEdit *consoleView()
{
    auto *output = new QTextEdit;
    output->setObjectName("console");
    output->setReadOnly(true);
    output->setLineWrapMode(QTextEdit::NoWrap);
    return output;
}

void styleTable(QTableWidget *table)
{
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setHighlightSections(false);
    table->setMinimumHeight(180);
}

QWidget *heroCard(const QString &eyebrow, const QString &title, const QString &description)
{
    auto *card = new QFrame;
    card->setObjectName("heroCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 22, 24, 22);
    layout->setSpacing(6);

    auto *eyebrowLabel = new QLabel(eyebrow.toUpper());
    eyebrowLabel->setObjectName("heroEyebrow");
    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName("heroTitle");
    titleLabel->setWordWrap(true);
    auto *descriptionLabel = new QLabel(description);
    descriptionLabel->setObjectName("heroDescription");
    descriptionLabel->setWordWrap(true);

    layout->addWidget(eyebrowLabel);
    layout->addWidget(titleLabel);
    layout->addWidget(descriptionLabel);
    return card;
}

QScrollArea *scrollAreaFor(QWidget *content)
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setObjectName("scrollViewport");
    scroll->viewport()->setAttribute(Qt::WA_StyledBackground, true);
    content->setObjectName("scrollContent");
    content->setAttribute(Qt::WA_StyledBackground, true);
    content->setAutoFillBackground(true);
    scroll->viewport()->setAutoFillBackground(true);
    scroll->setWidget(content);
    return scroll;
}

QString classDisplayName(const QString &name)
{
    if (name == "red_light") {
        return QStringLiteral("红灯");
    }
    if (name == "yellow_light") {
        return QStringLiteral("黄灯");
    }
    if (name == "green_light") {
        return QStringLiteral("绿灯");
    }
    if (name == "traffic_light") {
        return QStringLiteral("交通灯");
    }
    if (name == "all_off") {
        return QStringLiteral("灭灯");
    }
    return name;
}

QString metricDisplayName(const QString &name)
{
    if (name == "precision") {
        return QStringLiteral("精确率");
    }
    if (name == "recall") {
        return QStringLiteral("召回率");
    }
    if (name == "mAP50") {
        return QStringLiteral("mAP@50");
    }
    if (name == "box_loss") {
        return QStringLiteral("框损失");
    }
    if (name == "loss") {
        return QStringLiteral("总损失");
    }
    return name;
}

QStringList imageNameFilters()
{
    return {"*.jpg", "*.jpeg", "*.png", "*.bmp", "*.webp"};
}

QJsonObject makeDetection(const QString &label, double score, const QRect &rect)
{
    QJsonObject item;
    item["label"] = label;
    item["score"] = score;
    item["x"] = rect.x();
    item["y"] = rect.y();
    item["w"] = rect.width();
    item["h"] = rect.height();
    return item;
}

QString resolvedExecutablePath(const QString &program)
{
    const QString trimmed = program.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }

    const bool looksLikePath = trimmed.contains('/') || trimmed.contains('\\') || QFileInfo(trimmed).isAbsolute();
    if (looksLikePath) {
        const QFileInfo info(trimmed);
        return info.exists() ? info.absoluteFilePath() : QString();
    }

    return QStandardPaths::findExecutable(trimmed);
}

bool isWindowsStorePythonAlias(const QString &path)
{
    const QString normalized = QDir::fromNativeSeparators(path).toLower();
    return normalized.contains("/microsoft/windowsapps/python")
        || normalized.contains("/microsoft/windowsapps/python3");
}

QString defaultPythonExecutable()
{
    const QStringList candidates = {
        QDir(QDir::homePath()).filePath("AppData/Local/Programs/Python/Python312/python.exe"),
        QDir(QDir::homePath()).filePath("AppData/Local/Programs/Python/Python311/python.exe"),
        QDir(QDir::homePath()).filePath("AppData/Local/Programs/Python/Python310/python.exe"),
        QDir(QDir::homePath()).filePath("AppData/Local/Programs/Python/Python39/python.exe"),
        QDir(QDir::homePath()).filePath("AppData/Local/Programs/Python/Python38/python.exe"),
        QDir(QDir::homePath()).filePath("AppData/Local/Programs/Python/Python37/python.exe"),
        QStringLiteral("C:/Python312/python.exe"),
        QStringLiteral("C:/Python311/python.exe"),
        QStringLiteral("C:/Python310/python.exe"),
        QStringLiteral("C:/Python39/python.exe"),
        QStringLiteral("C:/Python38/python.exe"),
        QStringLiteral("C:/Python37/python.exe")
    };
    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.exists() && !isWindowsStorePythonAlias(info.absoluteFilePath())) {
            return info.absoluteFilePath();
        }
    }
    return QStringLiteral("python");
}

QString cleanProcessText(const QByteArray &data)
{
    QString text = QString::fromUtf8(data);
    if (text.contains(QChar::ReplacementCharacter)) {
        const QString localText = QString::fromLocal8Bit(data);
        if (!localText.contains(QChar::ReplacementCharacter)
            || localText.count(QChar::ReplacementCharacter) < text.count(QChar::ReplacementCharacter)) {
            text = localText;
        }
    }
    static const QRegularExpression ansiPattern(QStringLiteral("\\x1B\\[[0-?]*[ -/]*[@-~]"));
    static const QRegularExpression progressGlyphs(QStringLiteral("[\\x{2500}-\\x{257F}\\x{2580}-\\x{259F}]+"));
    text.remove(ansiPattern);
    text.remove(progressGlyphs);
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace('\r', '\n');
    return text;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_trainProcess(new QProcess(this))
    , m_quantProcess(new QProcess(this))
    , m_inferProcess(new QProcess(this))
{
    auto *tabs = new QTabWidget(this);
    tabs->setDocumentMode(true);
    tabs->setUsesScrollButtons(false);
    tabs->addTab(createAnnotationTab(), QStringLiteral("标注"));
    tabs->addTab(createTrainingTab(), QStringLiteral("训练"));
    tabs->addTab(createQuantizationTab(), QStringLiteral("量化"));
    tabs->addTab(createInferenceTab(), QStringLiteral("推理"));
    setCentralWidget(tabs);

    setStyleSheet(appStyleSheet());
    setMinimumSize(1280, 820);
    statusBar()->setSizeGripEnabled(true);
    statusBar()->showMessage(QStringLiteral("就绪"));
    setWindowTitle(QStringLiteral("交通灯训练工作台"));
    loadSettings();
}

MainWindow::~MainWindow()
{
    saveSettings();
    stopProcess(m_trainProcess);
    stopProcess(m_quantProcess);
    stopProcess(m_inferProcess);
}

QWidget *MainWindow::createAnnotationTab()
{
    auto *root = new QWidget;
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(18);
    rootLayout->addWidget(heroCard(QStringLiteral("数据集"),
                                   QStringLiteral("标注工作区"),
                                   QStringLiteral("浏览数据集分片，快速标注交通灯，并把画布保持在中心位置。")));

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    rootLayout->addWidget(splitter, 1);

    auto *leftContent = new QWidget;
    auto *leftLayout = new QVBoxLayout(leftContent);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(16);
    leftContent->setMinimumWidth(360);

    auto *datasetBox = panelBox(QStringLiteral("数据集"));
    auto *datasetLayout = new QVBoxLayout(datasetBox);
    datasetLayout->setSpacing(12);
    m_datasetEdit = pathEdit();
    m_datasetEdit->setPlaceholderText(QStringLiteral("选择数据集根目录或图片目录"));
    m_annotationSplitCombo = new QComboBox;
    m_annotationSplitCombo->addItem(QStringLiteral("训练集"), QStringLiteral("train"));
    m_annotationSplitCombo->addItem(QStringLiteral("验证集"), QStringLiteral("val"));
    auto *chooseDataset = button(QStringLiteral("浏览"), "primary");
    m_imageList = new QListWidget;
    m_imageList->setAlternatingRowColors(true);
    m_imageList->setSpacing(4);
    m_imageList->setUniformItemSizes(true);
    m_imageList->setMinimumHeight(180);
    datasetLayout->addWidget(mutedLabel(QStringLiteral("先选择数据分片，再从下方列表中选择图片。")));
    datasetLayout->addWidget(pathRow(m_datasetEdit, chooseDataset));
    datasetLayout->addWidget(new QLabel(QStringLiteral("当前分片")));
    datasetLayout->addWidget(m_annotationSplitCombo);
    datasetLayout->addWidget(m_imageList);

    auto *labelBox = panelBox(QStringLiteral("标注"));
    auto *labelLayout = new QVBoxLayout(labelBox);
    labelLayout->setSpacing(12);
    m_labelCombo = new QComboBox;
    for (const QString &name : m_classes) {
        m_labelCombo->addItem(classDisplayName(name), name);
    }
    auto *saveLabels = compactButton(QStringLiteral("保存"), "primary");
    auto *deleteBox = compactButton(QStringLiteral("删框"), "danger");
    auto *clearBoxes = compactButton(QStringLiteral("清空"));
    auto *addClass = compactButton(QStringLiteral("新增"));
    auto *renameClass = compactButton(QStringLiteral("重命名"));
    auto *deleteClass = compactButton(QStringLiteral("删除"), "danger");
    auto *undo = compactButton(QStringLiteral("撤销"));
    auto *redo = compactButton(QStringLiteral("重做"));
    undo->setEnabled(false);
    redo->setEnabled(false);
    labelLayout->addWidget(new QLabel(QStringLiteral("当前类别")));
    labelLayout->addWidget(m_labelCombo);
    auto *classActions = new QWidget;
    auto *classActionsLayout = new QGridLayout(classActions);
    classActionsLayout->setContentsMargins(0, 0, 0, 0);
    classActionsLayout->setHorizontalSpacing(8);
    classActionsLayout->setVerticalSpacing(8);
    classActionsLayout->addWidget(addClass, 0, 0);
    classActionsLayout->addWidget(renameClass, 0, 1);
    classActionsLayout->addWidget(deleteClass, 0, 2);
    labelLayout->addWidget(classActions);

    auto *boxActions = new QWidget;
    auto *boxActionsLayout = new QGridLayout(boxActions);
    boxActionsLayout->setContentsMargins(0, 0, 0, 0);
    boxActionsLayout->setHorizontalSpacing(8);
    boxActionsLayout->setVerticalSpacing(8);
    boxActionsLayout->addWidget(saveLabels, 0, 0);
    boxActionsLayout->addWidget(deleteBox, 0, 1);
    boxActionsLayout->addWidget(clearBoxes, 0, 2);
    boxActionsLayout->addWidget(undo, 1, 0);
    boxActionsLayout->addWidget(redo, 1, 1);
    labelLayout->addWidget(boxActions);
    labelLayout->addWidget(mutedLabel(QStringLiteral("拖拽画框；选中后可移动、缩放或切换类别。")));

    auto *annotationListBox = panelBox(QStringLiteral("标注列表"));
    auto *annotationListLayout = new QVBoxLayout(annotationListBox);
    annotationListLayout->setSpacing(8);
    m_annotationTable = new QTableWidget(0, 6);
    m_annotationTable->setHorizontalHeaderLabels({QStringLiteral("#"), QStringLiteral("类别"), "x", "y", "w", "h"});
    styleTable(m_annotationTable);
    m_annotationTable->setMinimumHeight(150);
    m_annotationTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_annotationTable->horizontalHeader()->setStretchLastSection(false);
    m_annotationTable->setColumnWidth(0, 40);
    m_annotationTable->setColumnWidth(1, 72);
    m_annotationTable->setColumnWidth(2, 54);
    m_annotationTable->setColumnWidth(3, 54);
    m_annotationTable->setColumnWidth(4, 54);
    m_annotationTable->setColumnWidth(5, 54);
    annotationListLayout->addWidget(m_annotationTable);

    auto *viewBox = panelBox(QStringLiteral("视图"));
    auto *viewLayout = new QGridLayout(viewBox);
    viewLayout->setSpacing(10);
    auto *zoomIn = compactButton(QStringLiteral("放大"));
    auto *zoomOut = compactButton(QStringLiteral("缩小"));
    auto *fit = compactButton(QStringLiteral("适配"));
    auto *panLeft = compactButton(QStringLiteral("左移"));
    auto *panRight = compactButton(QStringLiteral("右移"));
    auto *panUp = compactButton(QStringLiteral("上移"));
    auto *panDown = compactButton(QStringLiteral("下移"));
    auto *rotateLeft = compactButton(QStringLiteral("左旋"));
    auto *rotateRight = compactButton(QStringLiteral("右旋"));
    viewLayout->addWidget(zoomIn, 0, 0);
    viewLayout->addWidget(zoomOut, 0, 1);
    viewLayout->addWidget(fit, 0, 2);
    viewLayout->addWidget(panLeft, 1, 0);
    viewLayout->addWidget(panUp, 1, 1);
    viewLayout->addWidget(panRight, 1, 2);
    viewLayout->addWidget(rotateLeft, 2, 0);
    viewLayout->addWidget(panDown, 2, 1);
    viewLayout->addWidget(rotateRight, 2, 2);

    auto *statusBox = panelBox(QStringLiteral("状态"));
    auto *statusLayout = new QVBoxLayout(statusBox);
    m_annotationStatus = mutedLabel(QStringLiteral("尚未加载图片。"));
    statusLayout->addWidget(m_annotationStatus);

    leftLayout->addWidget(datasetBox);
    leftLayout->addWidget(labelBox);
    leftLayout->addWidget(annotationListBox);
    leftLayout->addWidget(viewBox);
    leftLayout->addWidget(statusBox);
    leftLayout->addStretch();

    auto *left = scrollAreaFor(leftContent);

    m_canvas = new AnnotationCanvas;
    auto *canvasBox = panelBox(QStringLiteral("画布"));
    auto *canvasLayout = new QVBoxLayout(canvasBox);
    canvasLayout->setContentsMargins(14, 14, 14, 14);
    canvasLayout->addWidget(m_canvas, 1);

    splitter->addWidget(left);
    splitter->addWidget(canvasBox);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({360, 980});

    connect(chooseDataset, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择数据集或图片目录"), m_datasetEdit->text());
        if (!dir.isEmpty()) {
            m_datasetEdit->setText(dir);
            QDir rootDir(dir);
            if (m_trainDatasetEdit && rootDir.exists("train")) {
                m_trainDatasetEdit->setText(rootDir.filePath("train"));
            }
            if (m_valDatasetEdit && rootDir.exists("val")) {
                m_valDatasetEdit->setText(rootDir.filePath("val"));
            }
            refreshImageList(dir);
        }
    });
    connect(m_annotationSplitCombo, &QComboBox::currentTextChanged, this, [this](const QString &) {
        refreshImageList(m_datasetEdit->text());
    });
    connect(m_imageList, &QListWidget::currentRowChanged, this, &MainWindow::loadImageByIndex);
    connect(m_annotationTable, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (m_canvas) {
            m_canvas->selectAnnotation(row);
        }
    });
    connect(m_labelCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index >= 0) {
            m_canvas->setCurrentLabel(m_labelCombo->itemData(index).toString());
        }
    });
    connect(deleteBox, &QPushButton::clicked, m_canvas, &AnnotationCanvas::deleteSelected);
    connect(clearBoxes, &QPushButton::clicked, m_canvas, &AnnotationCanvas::clearAnnotations);
    connect(addClass, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const QString name = QInputDialog::getText(this,
                                                   QStringLiteral("新增类别"),
                                                   QStringLiteral("类别名称"),
                                                   QLineEdit::Normal,
                                                   QString(),
                                                   &ok).trimmed();
        if (!ok || name.isEmpty()) {
            return;
        }
        if (m_classes.contains(name)) {
            QMessageBox::warning(this, QStringLiteral("类别已存在"), QStringLiteral("该类别名称已经存在。"));
            return;
        }
        m_classes.append(name);
        m_labelCombo->addItem(classDisplayName(name), name);
        m_labelCombo->setCurrentIndex(m_labelCombo->count() - 1);
    });
    connect(renameClass, &QPushButton::clicked, this, [this] {
        const int index = m_labelCombo->currentIndex();
        if (index < 0) {
            return;
        }
        const QString oldName = m_labelCombo->itemData(index).toString();
        bool ok = false;
        const QString newName = QInputDialog::getText(this,
                                                      QStringLiteral("重命名类别"),
                                                      QStringLiteral("类别名称"),
                                                      QLineEdit::Normal,
                                                      oldName,
                                                      &ok).trimmed();
        if (!ok || newName.isEmpty() || newName == oldName) {
            return;
        }
        if (m_classes.contains(newName)) {
            QMessageBox::warning(this, QStringLiteral("类别已存在"), QStringLiteral("该类别名称已经存在。"));
            return;
        }
        const int classIndex = m_classes.indexOf(oldName);
        if (classIndex >= 0) {
            m_classes[classIndex] = newName;
        }
        m_labelCombo->setItemText(index, classDisplayName(newName));
        m_labelCombo->setItemData(index, newName);
        m_canvas->replaceLabel(oldName, newName);
        m_canvas->setCurrentLabel(newName);
    });
    connect(deleteClass, &QPushButton::clicked, this, [this] {
        const int index = m_labelCombo->currentIndex();
        if (index < 0 || m_classes.size() <= 1) {
            QMessageBox::warning(this, QStringLiteral("无法删除类别"), QStringLiteral("至少需要保留一个类别。"));
            return;
        }
        const QString removed = m_labelCombo->itemData(index).toString();
        const int fallbackIndex = index == 0 ? 1 : 0;
        const QString fallback = m_labelCombo->itemData(fallbackIndex).toString();
        if (QMessageBox::question(this,
                                  QStringLiteral("删除类别"),
                                  QStringLiteral("删除类别“%1”？已有该类别的标注框会改为“%2”。").arg(classDisplayName(removed), classDisplayName(fallback)))
            != QMessageBox::Yes) {
            return;
        }
        m_canvas->removeLabel(removed, fallback);
        m_classes.removeAll(removed);
        m_labelCombo->removeItem(index);
        const int newIndex = qMax(0, m_labelCombo->findData(fallback));
        m_labelCombo->setCurrentIndex(newIndex);
    });
    connect(undo, &QPushButton::clicked, m_canvas, &AnnotationCanvas::undo);
    connect(redo, &QPushButton::clicked, m_canvas, &AnnotationCanvas::redo);
    connect(m_canvas, &AnnotationCanvas::historyChanged, this, [undo, redo](bool canUndo, bool canRedo) {
        undo->setEnabled(canUndo);
        redo->setEnabled(canRedo);
    });
    connect(saveLabels, &QPushButton::clicked, this, [this] {
        QString error;
        if (!m_canvas->saveAnnotations(m_classes, &error)) {
            QMessageBox::warning(this, QStringLiteral("保存失败"), error);
            return;
        }
        appendLog(QStringLiteral("已保存标注：") + m_canvas->labelsPath());
        statusBar()->showMessage(QStringLiteral("标注已保存。"), 3000);
    });
    connect(zoomIn, &QPushButton::clicked, this, [this] { m_canvas->setZoomFactor(m_canvas->zoomFactor() * 1.2); });
    connect(zoomOut, &QPushButton::clicked, this, [this] { m_canvas->setZoomFactor(m_canvas->zoomFactor() / 1.2); });
    connect(fit, &QPushButton::clicked, m_canvas, &AnnotationCanvas::fitToWindow);
    connect(panLeft, &QPushButton::clicked, this, [this] { m_canvas->panBy(-60, 0); });
    connect(panRight, &QPushButton::clicked, this, [this] { m_canvas->panBy(60, 0); });
    connect(panUp, &QPushButton::clicked, this, [this] { m_canvas->panBy(0, -60); });
    connect(panDown, &QPushButton::clicked, this, [this] { m_canvas->panBy(0, 60); });
    connect(rotateLeft, &QPushButton::clicked, this, [this] { m_canvas->rotateBy(-90); });
    connect(rotateRight, &QPushButton::clicked, this, [this] { m_canvas->rotateBy(90); });
    connect(m_canvas, &AnnotationCanvas::selectionChanged, this, [this](int index, const QString &label) {
        if (!label.isEmpty()) {
            const int comboIndex = m_labelCombo->findData(label);
            if (comboIndex >= 0) {
                m_labelCombo->blockSignals(true);
                m_labelCombo->setCurrentIndex(comboIndex);
                m_labelCombo->blockSignals(false);
            }
        }
        if (m_annotationTable) {
            m_annotationTable->blockSignals(true);
            if (index >= 0 && index < m_annotationTable->rowCount()) {
                m_annotationTable->selectRow(index);
            } else {
                m_annotationTable->clearSelection();
            }
            m_annotationTable->blockSignals(false);
        }
        m_annotationStatus->setText(index >= 0
                                        ? QStringLiteral("已选中框 #%1（%2）").arg(index + 1).arg(classDisplayName(label))
                                        : QStringLiteral("未选中任何标注框。"));
    });
    connect(m_canvas, &AnnotationCanvas::annotationsChanged, this, [this] {
        m_annotationStatus->setText(QStringLiteral("当前图片标注数量：%1").arg(m_canvas->annotations().size()));
        refreshAnnotationTable();
    });

    return root;
}

QWidget *MainWindow::createTrainingTab()
{
    auto *root = new QWidget;
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(18);
    rootLayout->addWidget(heroCard(QStringLiteral("训练"),
                                   QStringLiteral("模型训练"),
                                   QStringLiteral("集中配置数据集、训练参数和输出结果，日志与指标保持清晰可见。")));

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    rootLayout->addWidget(splitter, 1);

    auto *leftContent = new QWidget;
    auto *leftLayout = new QVBoxLayout(leftContent);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(16);
    leftContent->setMinimumWidth(420);

    auto *formBox = panelBox(QStringLiteral("训练配置"));
    auto *form = new QFormLayout(formBox);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignTop);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);
    m_trainDatasetEdit = pathEdit();
    m_trainDatasetEdit->setPlaceholderText(QStringLiteral("选择训练集目录"));
    m_valDatasetEdit = pathEdit();
    m_valDatasetEdit->setPlaceholderText(QStringLiteral("选择验证集目录，可选"));
    m_trainScriptEdit = pathEdit(defaultScriptPath("train_model.py"));
    m_trainScriptEdit->setPlaceholderText(QStringLiteral("训练脚本路径"));
    m_pythonEdit = pathEdit(defaultPythonExecutable());
    m_pythonEdit->setPlaceholderText(QStringLiteral("python.exe 路径"));
    m_epochSpin = new QSpinBox;
    m_epochSpin->setRange(1, 1000);
    m_epochSpin->setValue(80);
    m_batchSpin = new QSpinBox;
    m_batchSpin->setRange(1, 256);
    m_batchSpin->setValue(8);
    m_imgSizeSpin = new QSpinBox;
    m_imgSizeSpin->setRange(128, 2048);
    m_imgSizeSpin->setSingleStep(32);
    m_imgSizeSpin->setValue(960);
    m_lrSpin = new QDoubleSpinBox;
    m_lrSpin->setDecimals(5);
    m_lrSpin->setRange(0.00001, 1.0);
    m_lrSpin->setValue(0.00050);

    auto *trainBrowse = button(QStringLiteral("浏览"));
    auto *valBrowse = button(QStringLiteral("浏览"));
    auto *scriptBrowse = button(QStringLiteral("浏览"));
    form->addRow(QStringLiteral("训练集"), pathRow(m_trainDatasetEdit, trainBrowse));
    form->addRow(QStringLiteral("验证集"), pathRow(m_valDatasetEdit, valBrowse));
    form->addRow(QStringLiteral("Python"), m_pythonEdit);
    form->addRow(QStringLiteral("训练脚本"), pathRow(m_trainScriptEdit, scriptBrowse));
    form->addRow(QStringLiteral("训练轮数"), m_epochSpin);
    form->addRow(QStringLiteral("批大小"), m_batchSpin);
    form->addRow(QStringLiteral("图像尺寸"), m_imgSizeSpin);
    form->addRow(QStringLiteral("学习率"), m_lrSpin);

    auto *start = button(QStringLiteral("开始训练"), "primary");
    auto *stop = button(QStringLiteral("停止"), "danger");
    auto *buttonRow = new QWidget;
    auto *buttonLayout = new QHBoxLayout(buttonRow);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(10);
    buttonLayout->addWidget(start);
    buttonLayout->addWidget(stop);
    form->addRow(buttonRow);
    leftLayout->addWidget(formBox);

    auto *summaryBox = panelBox(QStringLiteral("输出结果"));
    auto *summaryLayout = new QVBoxLayout(summaryBox);
    summaryLayout->setSpacing(12);
    m_modelPathLabel = mutedLabel(QStringLiteral("模型文件：尚未生成。"));
    m_metricsTable = new QTableWidget(3, 2);
    m_metricsTable->setHorizontalHeaderLabels({QStringLiteral("指标"), QStringLiteral("数值")});
    styleTable(m_metricsTable);
    m_metricsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    const QStringList metricNames = {"precision", "recall", "mAP50"};
    for (int i = 0; i < metricNames.size(); ++i) {
        auto *nameItem = new QTableWidgetItem(metricDisplayName(metricNames[i]));
        nameItem->setData(Qt::UserRole, metricNames[i]);
        m_metricsTable->setItem(i, 0, nameItem);
        m_metricsTable->setItem(i, 1, new QTableWidgetItem("-"));
    }
    summaryLayout->addWidget(m_modelPathLabel);
    summaryLayout->addWidget(m_metricsTable);
    leftLayout->addWidget(summaryBox);
    leftLayout->addStretch();

    auto *left = scrollAreaFor(leftContent);

    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(16);
    auto *logBox = panelBox(QStringLiteral("训练日志"));
    auto *logLayout = new QVBoxLayout(logBox);
    m_trainOutput = consoleView();
    logLayout->addWidget(m_trainOutput, 1);
    rightLayout->addWidget(logBox, 1);

    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({460, 920});

    connect(trainBrowse, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择训练集目录"), m_trainDatasetEdit->text());
        if (!dir.isEmpty()) {
            m_trainDatasetEdit->setText(dir);
        }
    });
    connect(valBrowse, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择验证集目录"), m_valDatasetEdit->text());
        if (!dir.isEmpty()) {
            m_valDatasetEdit->setText(dir);
        }
    });
    connect(scriptBrowse, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("选择训练脚本"), m_trainScriptEdit->text(), QStringLiteral("Python (*.py)"));
        if (!file.isEmpty()) {
            m_trainScriptEdit->setText(file);
        }
    });
    connect(start, &QPushButton::clicked, this, [this] {
        if (m_trainProcess->state() != QProcess::NotRunning) {
            return;
        }
        const QString outDir = QDir(outputRoot()).filePath("training_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
        QStringList args;
        args << m_trainScriptEdit->text()
             << "--train" << m_trainDatasetEdit->text();
        if (!m_valDatasetEdit->text().trimmed().isEmpty()) {
            args << "--val" << m_valDatasetEdit->text();
        }
        args << "--epochs" << QString::number(m_epochSpin->value())
             << "--batch" << QString::number(m_batchSpin->value())
             << "--img-size" << QString::number(m_imgSizeSpin->value())
             << "--lr" << QString::number(m_lrSpin->value(), 'f', 5)
             << "--output" << outDir;
        m_trainOutput->clear();
        runProcess(m_trainProcess, m_pythonEdit->text(), args, m_trainOutput);
    });
    connect(stop, &QPushButton::clicked, this, [this] {
        if (m_trainProcess->state() == QProcess::NotRunning) {
            m_trainOutput->append(QStringLiteral("当前没有正在运行的训练进程。"));
            statusBar()->showMessage(QStringLiteral("没有训练进程在运行。"), 3000);
            return;
        }
        m_trainOutput->append(QStringLiteral("正在停止训练进程..."));
        stopProcess(m_trainProcess);
        m_trainOutput->append(QStringLiteral("已发送停止请求。"));
        statusBar()->showMessage(QStringLiteral("已发送停止请求。"), 3000);
    });
    connect(m_trainProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int code, QProcess::ExitStatus) {
        appendLog(QStringLiteral("训练结束，退出码：%1").arg(code));
        const QFileInfoList trainingDirs = QDir(outputRoot()).entryInfoList({"training_*"}, QDir::Dirs, QDir::Time);
        if (trainingDirs.isEmpty()) {
            return;
        }
        const QString latestDir = trainingDirs.first().filePath();
        QString modelPath = QDir(latestDir).filePath("best_model.pt");
        if (!QFileInfo::exists(modelPath)) {
            modelPath = QDir(latestDir).filePath("best_model.json");
        }
        if (QFileInfo::exists(modelPath)) {
            m_modelPathLabel->setText(QStringLiteral("模型文件：") + modelPath);
            if (m_quantInputEdit) {
                m_quantInputEdit->setText(modelPath);
            }
            const QString metricsPath = QFileInfo(modelPath).dir().filePath("metrics.json");
            updateMetrics(metricsPath);
            saveTrainingResultToDatabase(latestDir, modelPath, metricsPath);
        }
    });

    return root;
}

QWidget *MainWindow::createQuantizationTab()
{
    auto *root = new QWidget;
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(18);
    rootLayout->addWidget(heroCard(QStringLiteral("量化"),
                                   QStringLiteral("部署模型导出"),
                                   QStringLiteral("压缩训练后的模型，选择后端，并保持转换日志清晰可读。")));

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    rootLayout->addWidget(splitter, 1);

    auto *leftContent = new QWidget;
    auto *leftLayout = new QVBoxLayout(leftContent);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(16);
    leftContent->setMinimumWidth(420);

    auto *formBox = panelBox(QStringLiteral("量化配置"));
    auto *form = new QFormLayout(formBox);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignTop);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_quantInputEdit = pathEdit();
    m_quantInputEdit->setPlaceholderText(QStringLiteral("选择训练好的模型"));
    m_quantOutputEdit = pathEdit(QDir(outputRoot()).filePath("quantized"));
    m_quantOutputEdit->setPlaceholderText(QStringLiteral("量化输出目录"));
    m_calibrationEdit = pathEdit();
    m_calibrationEdit->setPlaceholderText(QStringLiteral("校准数据集，可选"));
    m_quantScriptEdit = pathEdit(defaultScriptPath("quantize_model.py"));
    m_quantScriptEdit->setPlaceholderText(QStringLiteral("量化脚本路径"));
    m_quantMethodCombo = new QComboBox;
    m_quantMethodCombo->addItem(QStringLiteral("训练后量化"), QStringLiteral("Post Training Quantization"));
    m_quantBackendCombo = new QComboBox;
    m_quantBackendCombo->addItem(QStringLiteral("ONNX Runtime"), QStringLiteral("ONNX Runtime"));
    m_quantBackendCombo->addItem(QStringLiteral("TensorRT"), QStringLiteral("TensorRT"));
    m_quantBackendCombo->addItem(QStringLiteral("PyTorch"), QStringLiteral("PyTorch"));
    m_bitsSpin = new QSpinBox;
    m_bitsSpin->setRange(4, 16);
    m_bitsSpin->setValue(8);

    auto makeFileRow = [this](QLineEdit *edit, const QString &title, const QString &filter) {
        auto *browse = button(QStringLiteral("浏览"));
        connect(browse, &QPushButton::clicked, this, [this, edit, title, filter] {
            const QString file = QFileDialog::getOpenFileName(this, title, edit->text(), filter);
            if (!file.isEmpty()) {
                edit->setText(file);
            }
        });
        return pathRow(edit, browse);
    };
    auto makeDirRow = [this](QLineEdit *edit, const QString &title) {
        auto *browse = button(QStringLiteral("浏览"));
        connect(browse, &QPushButton::clicked, this, [this, edit, title] {
            const QString dir = QFileDialog::getExistingDirectory(this, title, edit->text());
            if (!dir.isEmpty()) {
                edit->setText(dir);
            }
        });
        return pathRow(edit, browse);
    };

    form->addRow(QStringLiteral("输入模型"), makeFileRow(m_quantInputEdit, QStringLiteral("选择训练模型"), QStringLiteral("Model (*.json *.pt *.pth);;All (*)")));
    form->addRow(QStringLiteral("输出目录"), makeDirRow(m_quantOutputEdit, QStringLiteral("选择输出目录")));
    form->addRow(QStringLiteral("校准数据"), makeDirRow(m_calibrationEdit, QStringLiteral("选择校准数据集")));
    form->addRow(QStringLiteral("量化脚本"), makeFileRow(m_quantScriptEdit, QStringLiteral("选择量化脚本"), QStringLiteral("Python (*.py)")));
    form->addRow(QStringLiteral("量化方式"), m_quantMethodCombo);
    form->addRow(QStringLiteral("量化途径"), m_quantBackendCombo);
    form->addRow(QStringLiteral("位宽"), m_bitsSpin);

    auto *start = button(QStringLiteral("开始量化"), "primary");
    auto *stop = button(QStringLiteral("停止"), "danger");
    auto *buttonRow = new QWidget;
    auto *buttonLayout = new QHBoxLayout(buttonRow);
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(10);
    buttonLayout->addWidget(start);
    buttonLayout->addWidget(stop);
    form->addRow(buttonRow);
    leftLayout->addWidget(formBox);

    auto *summaryBox = panelBox(QStringLiteral("量化结果"));
    auto *summaryLayout = new QVBoxLayout(summaryBox);
    summaryLayout->setSpacing(12);
    m_quantModelLabel = mutedLabel(QStringLiteral("量化模型：尚未生成。"));
    summaryLayout->addWidget(m_quantModelLabel);
    leftLayout->addWidget(summaryBox);
    leftLayout->addStretch();

    auto *left = scrollAreaFor(leftContent);

    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(16);
    auto *logBox = panelBox(QStringLiteral("量化日志"));
    auto *logLayout = new QVBoxLayout(logBox);
    m_quantOutput = consoleView();
    logLayout->addWidget(m_quantOutput, 1);
    rightLayout->addWidget(logBox, 1);

    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({460, 920});

    connect(start, &QPushButton::clicked, this, [this] {
        if (m_quantProcess->state() != QProcess::NotRunning) {
            return;
        }
        QStringList args;
        args << m_quantScriptEdit->text()
             << "--input" << m_quantInputEdit->text()
             << "--output" << m_quantOutputEdit->text();
        if (!m_calibrationEdit->text().trimmed().isEmpty()) {
            args << "--calibration" << m_calibrationEdit->text();
        }
        args << "--method" << m_quantMethodCombo->currentData().toString()
             << "--backend" << m_quantBackendCombo->currentData().toString()
             << "--bits" << QString::number(m_bitsSpin->value());
        m_quantOutput->clear();
        runProcess(m_quantProcess, m_pythonEdit->text().isEmpty() ? "python" : m_pythonEdit->text(), args, m_quantOutput);
    });
    connect(stop, &QPushButton::clicked, this, [this] {
        if (m_quantProcess->state() == QProcess::NotRunning) {
            m_quantOutput->append(QStringLiteral("当前没有正在运行的量化进程。"));
            return;
        }
        m_quantOutput->append(QStringLiteral("正在停止量化进程..."));
        stopProcess(m_quantProcess);
    });
    connect(m_quantProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int code, QProcess::ExitStatus) {
        appendLog(QStringLiteral("量化结束，退出码：%1").arg(code));
        const QString modelPath = QDir(m_quantOutputEdit->text()).filePath("exported_model.json");
        if (QFileInfo::exists(modelPath)) {
            m_quantModelLabel->setText(QStringLiteral("量化模型：") + modelPath);
            if (m_inferModelEdit) {
                m_inferModelEdit->setText(modelPath);
            }
        }
    });
    return root;
}

QWidget *MainWindow::createInferenceTab()
{
    auto *root = new QWidget;
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(24, 24, 24, 24);
    rootLayout->setSpacing(18);
    rootLayout->addWidget(heroCard(QStringLiteral("推理"),
                                   QStringLiteral("推理预览"),
                                   QStringLiteral("选择推理方式和模型，在大尺寸预览中查看检测结果。")));

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    rootLayout->addWidget(splitter, 1);

    auto *leftContent = new QWidget;
    auto *leftLayout = new QVBoxLayout(leftContent);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(16);
    leftContent->setMinimumWidth(420);

    m_inferImageEdit = pathEdit();
    m_inferImageEdit->setPlaceholderText(QStringLiteral("选择待推理图片"));
    m_inferModelEdit = pathEdit();
    m_inferModelEdit->setPlaceholderText(QStringLiteral("选择训练模型或量化模型"));
    m_inferScriptEdit = pathEdit(defaultScriptPath("infer_model.py"));
    m_inferScriptEdit->setPlaceholderText(QStringLiteral("推理脚本路径"));
    m_inferModeCombo = new QComboBox;
    m_inferModeCombo->addItem(QStringLiteral("Python推理训练模型"), QStringLiteral("python_train"));
    m_inferModeCombo->addItem(QStringLiteral("C++推理量化模型"), QStringLiteral("cpp_quantized"));
    m_inferConfSpin = new QDoubleSpinBox;
    m_inferConfSpin->setDecimals(2);
    m_inferConfSpin->setRange(0.01, 1.0);
    m_inferConfSpin->setSingleStep(0.05);
    m_inferConfSpin->setValue(0.15);
    m_inferConfSpin->setMinimumWidth(150);
    m_inferIouSpin = new QDoubleSpinBox;
    m_inferIouSpin->setDecimals(2);
    m_inferIouSpin->setRange(0.05, 1.0);
    m_inferIouSpin->setSingleStep(0.05);
    m_inferIouSpin->setValue(0.50);
    m_inferIouSpin->setMinimumWidth(150);
    m_inferImgSizeSpin = new QSpinBox;
    m_inferImgSizeSpin->setRange(128, 2048);
    m_inferImgSizeSpin->setSingleStep(32);
    m_inferImgSizeSpin->setValue(960);
    m_inferImgSizeSpin->setMinimumWidth(150);
    m_inferMaxDetSpin = new QSpinBox;
    m_inferMaxDetSpin->setRange(1, 300);
    m_inferMaxDetSpin->setValue(20);
    m_inferMaxDetSpin->setMinimumWidth(150);

    auto *chooseImage = button(QStringLiteral("浏览"));
    auto *chooseModel = button(QStringLiteral("浏览"));
    auto *chooseScript = button(QStringLiteral("浏览"));
    auto *run = button(QStringLiteral("开始推理"), "primary");
    auto *stop = button(QStringLiteral("停止"), "danger");

    auto *controlsBox = panelBox(QStringLiteral("推理配置"));
    auto *controls = new QFormLayout(controlsBox);
    controls->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    controls->setFormAlignment(Qt::AlignTop);
    controls->setHorizontalSpacing(14);
    controls->setVerticalSpacing(12);
    controls->addRow(QStringLiteral("图片"), pathRow(m_inferImageEdit, chooseImage));
    controls->addRow(QStringLiteral("模型"), pathRow(m_inferModelEdit, chooseModel));
    controls->addRow(QStringLiteral("推理方式"), m_inferModeCombo);
    controls->addRow(QStringLiteral("推理脚本"), pathRow(m_inferScriptEdit, chooseScript));
    auto *inferParams = new QWidget;
    auto *inferParamsLayout = new QGridLayout(inferParams);
    inferParamsLayout->setContentsMargins(0, 0, 0, 0);
    inferParamsLayout->setHorizontalSpacing(10);
    inferParamsLayout->setVerticalSpacing(8);
    inferParamsLayout->addWidget(new QLabel(QStringLiteral("置信度")), 0, 0);
    inferParamsLayout->addWidget(m_inferConfSpin, 0, 1);
    inferParamsLayout->addWidget(new QLabel(QStringLiteral("IOU")), 1, 0);
    inferParamsLayout->addWidget(m_inferIouSpin, 1, 1);
    inferParamsLayout->addWidget(new QLabel(QStringLiteral("图像尺寸")), 2, 0);
    inferParamsLayout->addWidget(m_inferImgSizeSpin, 2, 1);
    inferParamsLayout->addWidget(new QLabel(QStringLiteral("最大数量")), 3, 0);
    inferParamsLayout->addWidget(m_inferMaxDetSpin, 3, 1);
    inferParamsLayout->setColumnStretch(1, 1);
    controls->addRow(QStringLiteral("参数"), inferParams);
    auto *runRow = new QWidget;
    auto *runLayout = new QHBoxLayout(runRow);
    runLayout->setContentsMargins(0, 0, 0, 0);
    runLayout->setSpacing(10);
    runLayout->addWidget(run);
    runLayout->addWidget(stop);
    controls->addRow(runRow);
    leftLayout->addWidget(controlsBox);

    auto *detectionsBox = panelBox(QStringLiteral("检测结果"));
    auto *detectionsLayout = new QVBoxLayout(detectionsBox);
    m_inferTable = new QTableWidget(0, 6);
    m_inferTable->setHorizontalHeaderLabels({QStringLiteral("类别"), QStringLiteral("置信度"), "x", "y", "w", "h"});
    styleTable(m_inferTable);
    m_inferTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_inferTable->horizontalHeader()->setStretchLastSection(false);
    m_inferTable->setColumnWidth(0, 72);
    m_inferTable->setColumnWidth(1, 86);
    m_inferTable->setColumnWidth(2, 54);
    m_inferTable->setColumnWidth(3, 54);
    m_inferTable->setColumnWidth(4, 54);
    m_inferTable->setColumnWidth(5, 54);
    detectionsLayout->addWidget(m_inferTable);
    leftLayout->addWidget(detectionsBox, 1);

    auto *logBox = panelBox(QStringLiteral("推理日志"));
    auto *logLayout = new QVBoxLayout(logBox);
    m_inferOutput = consoleView();
    logLayout->addWidget(m_inferOutput, 1);
    leftLayout->addWidget(logBox, 1);

    auto *left = scrollAreaFor(leftContent);

    auto *previewBox = panelBox(QStringLiteral("预览"));
    auto *previewLayout = new QVBoxLayout(previewBox);
    m_inferPreview = new QLabel;
    m_inferPreview->setObjectName("previewSurface");
    m_inferPreview->setAlignment(Qt::AlignCenter);
    m_inferPreview->setMinimumSize(720, 520);
    m_inferPreview->setText(QStringLiteral("加载图片后，在这里显示推理预览。"));
    previewLayout->addWidget(m_inferPreview, 1);

    splitter->addWidget(left);
    splitter->addWidget(previewBox);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({460, 920});

    connect(chooseImage, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("选择图片"), m_inferImageEdit->text(), QStringLiteral("Images (*.jpg *.jpeg *.png *.bmp *.webp)"));
        if (!file.isEmpty()) {
            m_inferImageEdit->setText(file);
        }
    });
    connect(chooseModel, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("选择模型"), m_inferModelEdit->text(), QStringLiteral("Model (*.json *.onnx *.engine *.pt *.pth);;All (*)"));
        if (!file.isEmpty()) {
            m_inferModelEdit->setText(file);
        }
    });
    connect(chooseScript, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("选择推理脚本"), m_inferScriptEdit->text(), QStringLiteral("Python (*.py)"));
        if (!file.isEmpty()) {
            m_inferScriptEdit->setText(file);
        }
    });
    connect(run, &QPushButton::clicked, this, [this] {
        const QString mode = m_inferModeCombo ? m_inferModeCombo->currentData().toString() : QStringLiteral("python_train");
        if (mode == QStringLiteral("cpp_quantized")) {
            runCppInference();
            return;
        }
        if (m_inferProcess->state() != QProcess::NotRunning) {
            return;
        }
        m_inferOutput->clear();
        const QStringList args = {
            m_inferScriptEdit->text(),
            "--model", m_inferModelEdit->text(),
            "--image", m_inferImageEdit->text(),
            "--backend", QStringLiteral("auto"),
            "--conf", QString::number(m_inferConfSpin->value(), 'f', 2),
            "--iou", QString::number(m_inferIouSpin->value(), 'f', 2),
            "--img-size", QString::number(m_inferImgSizeSpin->value()),
            "--max-det", QString::number(m_inferMaxDetSpin->value())
        };
        runProcess(m_inferProcess, m_pythonEdit && !m_pythonEdit->text().isEmpty() ? m_pythonEdit->text() : "python", args, m_inferOutput);
    });
    connect(stop, &QPushButton::clicked, this, [this] {
        if (m_inferProcess->state() == QProcess::NotRunning) {
            m_inferOutput->append(QStringLiteral("当前没有正在运行的 Python 推理进程。"));
            return;
        }
        m_inferOutput->append(QStringLiteral("正在停止推理进程..."));
        stopProcess(m_inferProcess);
    });
    connect(m_inferProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int, QProcess::ExitStatus) {
        const QString text = m_inferOutput->toPlainText();
        const QRegularExpression re("(\\{\\s*\"detections\"[\\s\\S]*\\})");
        const auto match = re.match(text);
        if (!match.hasMatch()) {
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(match.captured(1).toUtf8());
        QList<QJsonObject> detections;
        for (const QJsonValue &value : doc.object()["detections"].toArray()) {
            detections.append(value.toObject());
        }
        renderInferencePreview(QImage(m_inferImageEdit->text()), detections);
        fillInferenceTable(detections);
    });

    return root;
}

void MainWindow::loadSettings()
{
    QSettings settings;
    const QString dataset = settings.value("dataset").toString();
    if (!dataset.isEmpty()) {
        m_datasetEdit->setText(dataset);
        refreshImageList(dataset);
    }
    m_trainDatasetEdit->setText(settings.value("trainDataset").toString());
    m_valDatasetEdit->setText(settings.value("valDataset").toString());
    QString python = settings.value("python", defaultPythonExecutable()).toString();
    const QString resolvedPython = resolvedExecutablePath(python);
    if (python.trimmed().isEmpty() || (!resolvedPython.isEmpty() && isWindowsStorePythonAlias(resolvedPython))) {
        python = defaultPythonExecutable();
    }
    m_pythonEdit->setText(python);
}

void MainWindow::saveSettings()
{
    QSettings settings;
    if (m_datasetEdit) {
        settings.setValue("dataset", m_datasetEdit->text());
    }
    if (m_trainDatasetEdit) {
        settings.setValue("trainDataset", m_trainDatasetEdit->text());
        settings.setValue("valDataset", m_valDatasetEdit->text());
        settings.setValue("python", m_pythonEdit->text());
    }
}

void MainWindow::appendLog(const QString &text)
{
    statusBar()->showMessage(text, 5000);
}

void MainWindow::refreshImageList(const QString &datasetDir)
{
    m_imageList->clear();
    QDir dir(datasetDir);
    const QString split = m_annotationSplitCombo ? m_annotationSplitCombo->currentData().toString() : QString();
    if (!split.isEmpty() && dir.exists(split)) {
        dir.cd(split);
    }
    if (dir.dirName().toLower() != "images" && dir.exists("images")) {
        dir.cd("images");
    }

    const QFileInfoList files = dir.entryInfoList(imageNameFilters(), QDir::Files, QDir::Name);
    for (const QFileInfo &file : files) {
        auto *item = new QListWidgetItem(file.fileName());
        item->setData(Qt::UserRole, file.absoluteFilePath());
        m_imageList->addItem(item);
    }
    if (files.isEmpty()) {
        const QString location = dir.absolutePath();
        const QString splitName = split == "train" ? QStringLiteral("训练集") : (split == "val" ? QStringLiteral("验证集") : QStringLiteral("-"));
        m_annotationStatus->setText(QStringLiteral("分片“%1”中未找到图片：%2").arg(splitName, location));
    } else {
        const QString splitName = split == "train" ? QStringLiteral("训练集") : (split == "val" ? QStringLiteral("验证集") : QStringLiteral("-"));
        m_annotationStatus->setText(QStringLiteral("已加载“%1”，共 %2 张图片。").arg(splitName).arg(files.size()));
        m_imageList->setCurrentRow(0);
    }
}

void MainWindow::refreshAnnotationTable()
{
    if (!m_annotationTable || !m_canvas) {
        return;
    }
    const QList<AnnotationBox> boxes = m_canvas->annotations();
    m_annotationTable->blockSignals(true);
    m_annotationTable->setRowCount(boxes.size());
    for (int row = 0; row < boxes.size(); ++row) {
        const AnnotationBox &box = boxes[row];
        const QRectF rect = box.rect;
        const QStringList values = {
            QString::number(row + 1),
            classDisplayName(box.label),
            QString::number(rect.x(), 'f', 0),
            QString::number(rect.y(), 'f', 0),
            QString::number(rect.width(), 'f', 0),
            QString::number(rect.height(), 'f', 0)
        };
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values[column]);
            item->setTextAlignment(Qt::AlignCenter);
            m_annotationTable->setItem(row, column, item);
        }
    }
    m_annotationTable->blockSignals(false);
}

void MainWindow::loadImageByIndex(int row)
{
    if (row < 0 || row >= m_imageList->count()) {
        return;
    }
    const QString file = m_imageList->item(row)->data(Qt::UserRole).toString();
    if (!m_canvas->loadImage(file)) {
        QMessageBox::warning(this, QStringLiteral("加载失败"), QStringLiteral("无法打开图片：") + file);
        return;
    }
    QString error;
    if (!m_canvas->loadAnnotations(m_classes, &error)) {
        QMessageBox::warning(this, QStringLiteral("标注加载失败"), error);
    }
    if (m_inferImageEdit) {
        m_inferImageEdit->setText(file);
    }
}

void MainWindow::runProcess(QProcess *process, const QString &program, const QStringList &arguments, QTextEdit *output)
{
    QString selectedProgram = program.trimmed();
    QString executable = resolvedExecutablePath(selectedProgram);
    if (!selectedProgram.isEmpty() && !executable.isEmpty() && isWindowsStorePythonAlias(executable)) {
        const QString detected = defaultPythonExecutable();
        const QString detectedExecutable = resolvedExecutablePath(detected);
        if (!detectedExecutable.isEmpty() && !isWindowsStorePythonAlias(detectedExecutable)) {
            output->append("Python path points to the Microsoft Store app alias; using detected interpreter instead:");
            output->append(detectedExecutable);
            selectedProgram = detected;
            executable = detectedExecutable;
            if (m_pythonEdit) {
                m_pythonEdit->setText(detectedExecutable);
            }
        }
    }
    output->append("Command: " + selectedProgram + " " + arguments.join(' '));

    if (selectedProgram.isEmpty()) {
        output->append("Start failed: Python path is empty. Set the full path to python.exe.");
        return;
    }

    if (executable.isEmpty()) {
        output->append("Start failed: executable not found: " + selectedProgram);
        output->append("Install Python, or set the real python.exe path, for example C:/Users/your-name/AppData/Local/Programs/Python/Python312/python.exe.");
        return;
    }

    if (isWindowsStorePythonAlias(executable)) {
        output->append("Start failed: current Python points to the Microsoft Store app alias, not a real interpreter:");
        output->append(executable);
        output->append("Install Python and set the real python.exe path, or disable python.exe/python3.exe in Windows App execution aliases.");
        return;
    }

    if (!arguments.isEmpty()) {
        const QFileInfo scriptInfo(arguments.first());
        if (scriptInfo.suffix().compare("py", Qt::CaseInsensitive) == 0 && !scriptInfo.exists()) {
            output->append("Start failed: script file does not exist: " + arguments.first());
            return;
        }
    }

    output->append("Executable: " + executable);
    disconnect(process, nullptr, output, nullptr);
    connect(process, &QProcess::readyReadStandardOutput, output, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(cleanProcessText(process->readAllStandardOutput()));
        output->moveCursor(QTextCursor::End);
    });
    connect(process, &QProcess::readyReadStandardError, output, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(cleanProcessText(process->readAllStandardError()));
        output->moveCursor(QTextCursor::End);
    });
    connect(process, &QProcess::errorOccurred, output, [process, output](QProcess::ProcessError error) {
        output->append(QString("Process error %1: %2").arg(error).arg(process->errorString()));
    });
    process->setProcessChannelMode(QProcess::SeparateChannels);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("PYTHONUNBUFFERED", "1");
    env.insert("PYTHONIOENCODING", "utf-8");
    process->setProcessEnvironment(env);
    process->start(executable, arguments);
    if (!process->waitForStarted(3000)) {
        output->append("Start failed: " + process->errorString());
    }
}

void MainWindow::stopProcess(QProcess *process)
{
    if (!process || process->state() == QProcess::NotRunning) {
        return;
    }
#ifdef Q_OS_WIN
    const qint64 pid = process->processId();
    if (pid > 0) {
        QProcess killer;
        killer.start(QStringLiteral("taskkill"),
                     {QStringLiteral("/PID"), QString::number(pid), QStringLiteral("/T"), QStringLiteral("/F")});
        killer.waitForFinished(5000);
    }
#else
    process->terminate();
    if (!process->waitForFinished(2000)) {
        process->kill();
        process->waitForFinished(1000);
    }
#endif
    if (process->state() != QProcess::NotRunning) {
        process->kill();
        process->waitForFinished(1000);
    }
}

QString MainWindow::defaultScriptPath(const QString &name) const
{
    return QDir(QStringLiteral(APP_SOURCE_DIR)).filePath("scripts/" + name);
}

QString MainWindow::outputRoot() const
{
    const QString path = QDir(QStringLiteral(APP_SOURCE_DIR)).filePath("runs");
    QDir().mkpath(path);
    return path;
}

void MainWindow::updateMetrics(const QString &metricsPath)
{
    QFile file(metricsPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonObject metrics = QJsonDocument::fromJson(file.readAll()).object();
    for (int row = 0; row < m_metricsTable->rowCount(); ++row) {
        const QTableWidgetItem *nameItem = m_metricsTable->item(row, 0);
        QTableWidgetItem *valueItem = m_metricsTable->item(row, 1);
        if (!nameItem || !valueItem) {
            continue;
        }
        const QString key = nameItem->data(Qt::UserRole).toString();
        const QJsonValue value = metrics.value(key);
        valueItem->setText(value.isDouble() ? QString::number(value.toDouble(), 'f', 4) : QStringLiteral("-"));
    }
}

void MainWindow::saveTrainingResultToDatabase(const QString &runDir, const QString &modelPath, const QString &metricsPath)
{
    QFile metricsFile(metricsPath);
    QJsonObject metrics;
    QByteArray metricsJson;
    if (metricsFile.open(QIODevice::ReadOnly)) {
        metricsJson = metricsFile.readAll();
        metrics = QJsonDocument::fromJson(metricsJson).object();
    }

    const QString connectionName = QStringLiteral("training_results_connection");
    if (QSqlDatabase::contains(connectionName)) {
        QSqlDatabase::removeDatabase(connectionName);
    }

    const QString dbPath = QDir(outputRoot()).filePath(QStringLiteral("training_results.db"));
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(dbPath);
    if (!db.open()) {
        const QString message = QStringLiteral("数据库保存失败：") + db.lastError().text();
        appendLog(message);
        if (m_trainOutput) {
            m_trainOutput->append(message);
        }
        return;
    }

        QSqlQuery query(db);
        if (!query.exec(QStringLiteral(
                "CREATE TABLE IF NOT EXISTS training_results ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "created_at TEXT NOT NULL,"
                "run_dir TEXT NOT NULL,"
                "model_path TEXT NOT NULL,"
                "metrics_path TEXT,"
                "precision REAL,"
                "recall REAL,"
                "map50 REAL,"
                "metrics_json TEXT"
                ")"))) {
            const QString message = QStringLiteral("数据库建表失败：") + query.lastError().text();
            appendLog(message);
            if (m_trainOutput) {
                m_trainOutput->append(message);
            }
            db.close();
            return;
        }

        query.prepare(QStringLiteral(
            "INSERT INTO training_results "
            "(created_at, run_dir, model_path, metrics_path, precision, recall, map50, metrics_json) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
        query.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
        query.addBindValue(QDir(runDir).absolutePath());
        query.addBindValue(QFileInfo(modelPath).absoluteFilePath());
        query.addBindValue(QFileInfo(metricsPath).absoluteFilePath());
        query.addBindValue(metrics.value(QStringLiteral("precision")).toDouble());
        query.addBindValue(metrics.value(QStringLiteral("recall")).toDouble());
        query.addBindValue(metrics.value(QStringLiteral("mAP50")).toDouble());
        query.addBindValue(QString::fromUtf8(metricsJson));
        if (!query.exec()) {
            const QString message = QStringLiteral("数据库写入失败：") + query.lastError().text();
            appendLog(message);
            if (m_trainOutput) {
                m_trainOutput->append(message);
            }
        } else {
            const QString message = QStringLiteral("训练结果已保存到数据库：") + dbPath;
            appendLog(message);
            if (m_trainOutput) {
                m_trainOutput->append(message);
            }
        }

        db.close();
    }
    QSqlDatabase::removeDatabase(connectionName);
}

void MainWindow::runCppInference()
{
    if (m_inferProcess->state() != QProcess::NotRunning) {
        m_inferOutput->append(QStringLiteral("Python 推理正在运行，请停止后再执行 C++ 推理。"));
        return;
    }
    m_inferOutput->clear();
    const QString modelPath = m_inferModelEdit ? m_inferModelEdit->text().trimmed() : QString();
    const QString imagePath = m_inferImageEdit ? m_inferImageEdit->text().trimmed() : QString();
    if (modelPath.isEmpty()) {
        m_inferOutput->append(QStringLiteral("C++ 推理失败：请选择量化后的 ONNX 模型或 exported_model.json。"));
        return;
    }
    if (imagePath.isEmpty()) {
        m_inferOutput->append(QStringLiteral("C++ 推理失败：请选择待推理图片。"));
        return;
    }

    OnnxRuntimeDetector::Options options;
    options.imageSize = m_inferImgSizeSpin ? m_inferImgSizeSpin->value() : 960;
    options.confidence = m_inferConfSpin ? m_inferConfSpin->value() : 0.15;
    options.iou = m_inferIouSpin ? m_inferIouSpin->value() : 0.50;
    options.maxDetections = m_inferMaxDetSpin ? m_inferMaxDetSpin->value() : 20;
    options.classes = m_classes;

    m_inferOutput->append(QStringLiteral("C++ ONNX Runtime 推理开始"));
    m_inferOutput->append(QStringLiteral("Model: ") + modelPath);
    m_inferOutput->append(QStringLiteral("Image: ") + imagePath);

    QStringList logs;
    QString error;
    const QList<QJsonObject> detections = OnnxRuntimeDetector::run(modelPath, imagePath, options, &logs, &error);
    for (const QString &line : std::as_const(logs)) {
        m_inferOutput->append(line);
    }
    if (!error.isEmpty()) {
        m_inferOutput->append(QStringLiteral("C++ 推理失败：") + error);
        return;
    }
    renderInferencePreview(QImage(imagePath), detections);
    fillInferenceTable(detections);
    m_inferOutput->append(QStringLiteral("C++ 推理完成，检测数量：%1").arg(detections.size()));
}

QList<QJsonObject> MainWindow::detectTrafficLights(const QImage &image) const
{
    struct ColorRule {
        QString label;
        int minR;
        int minG;
        int minB;
        int maxR;
        int maxG;
        int maxB;
    };
    const QList<ColorRule> rules = {
        {"red_light", 150, 0, 0, 255, 115, 115},
        {"yellow_light", 150, 120, 0, 255, 255, 120},
        {"green_light", 0, 130, 0, 120, 255, 140}
    };

    QList<QJsonObject> detections;
    for (const ColorRule &rule : rules) {
        int minX = image.width();
        int minY = image.height();
        int maxX = -1;
        int maxY = -1;
        int count = 0;
        for (int y = 0; y < image.height(); ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                const QColor c(line[x]);
                if (c.red() >= rule.minR && c.red() <= rule.maxR &&
                    c.green() >= rule.minG && c.green() <= rule.maxG &&
                    c.blue() >= rule.minB && c.blue() <= rule.maxB) {
                    minX = qMin(minX, x);
                    minY = qMin(minY, y);
                    maxX = qMax(maxX, x);
                    maxY = qMax(maxY, y);
                    ++count;
                }
            }
        }
        const int minPixels = qMax(20, image.width() * image.height() / 5000);
        if (count >= minPixels && maxX > minX && maxY > minY) {
            const QRect rect(QPoint(minX, minY), QPoint(maxX, maxY));
            const double score = qMin(0.99, 0.55 + count / static_cast<double>(image.width() * image.height()) * 20.0);
            detections.append(makeDetection(rule.label, score, rect));
        }
    }
    if (detections.isEmpty()) {
        const int w = qMax(24, image.width() / 5);
        const int h = qMax(32, image.height() / 4);
        const QRect rect((image.width() - w) / 2, (image.height() - h) / 2, w, h);
        detections.append(makeDetection("all_off", 0.80, rect));
    }
    return detections;
}

void MainWindow::renderInferencePreview(const QImage &image, const QList<QJsonObject> &detections)
{
    if (image.isNull()) {
        return;
    }

    QImage canvas = image.convertToFormat(QImage::Format_ARGB32);
    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QFont f = painter.font();
    f.setBold(true);
    painter.setFont(f);
    for (const QJsonObject &det : detections) {
        const QRect rect(det["x"].toInt(), det["y"].toInt(), det["w"].toInt(), det["h"].toInt());
        painter.setPen(QPen(QColor(255, 208, 64), qMax(2, image.width() / 350)));
        painter.drawRect(rect);
        const QString label = QString("%1 %2").arg(det["label"].toString()).arg(det["score"].toDouble(), 0, 'f', 2);
        const QRect textRect(rect.left(), qMax(0, rect.top() - 26), painter.fontMetrics().horizontalAdvance(label) + 14, 24);
        painter.fillRect(textRect, QColor(20, 20, 20, 210));
        painter.setPen(Qt::white);
        painter.drawText(textRect.adjusted(7, 0, -7, 0), Qt::AlignVCenter, label);
    }

    m_inferPreview->setPixmap(QPixmap::fromImage(canvas).scaled(m_inferPreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void MainWindow::fillInferenceTable(const QList<QJsonObject> &detections)
{
    m_inferTable->setRowCount(detections.size());
    for (int row = 0; row < detections.size(); ++row) {
        const QJsonObject det = detections[row];
        const QStringList values = {
            classDisplayName(det["label"].toString()),
            QString::number(det["score"].toDouble(), 'f', 3),
            QString::number(det["x"].toInt()),
            QString::number(det["y"].toInt()),
            QString::number(det["w"].toInt()),
            QString::number(det["h"].toInt())
        };
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values[column]);
            item->setTextAlignment(Qt::AlignCenter);
            m_inferTable->setItem(row, column, item);
        }
    }
}
