#include "Engine.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRectF>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSize>
#include <QSpinBox>
#include <QSplitter>
#include <QStringList>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QToolTip>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <string>
#include <vector>

namespace {
    // Catppuccin Mocha palette
    const QColor kBase("#1e1e2e");
    const QColor kMantle("#181825");
    const QColor kCrust("#11111b");
    const QColor kSurface0("#313244");
    const QColor kSurface1("#45475a");
    const QColor kOverlay0("#6c7086");
    const QColor kSubtext0("#a6adc8");
    const QColor kText("#cdd6f4");
    const QColor kBlue("#89b4fa");
    const QColor kGreen("#a6e3a1");
    const QColor kPeach("#fab387");
    const QColor kRed("#f38ba8");

    QColor colorForLabel(const std::string &label) {
        static const std::vector<QColor> kPalette = {
            QColor("#89b4fa"), // blue
            QColor("#a6e3a1"), // green
            QColor("#f9e2af"), // yellow
            QColor("#fab387"), // peach
            QColor("#94e2d5"), // teal
            QColor("#f5c2e7"), // pink
            QColor("#89dceb"), // sky
            QColor("#f2cdcd"), // flamingo
        };
        if (label.size() >= 2 && (label[0] == 'P' || label[0] == 'p')) {
            try {
                std::size_t pos = 0;
                const int id = std::stoi(label.substr(1), &pos);
                if (pos == label.size() - 1 && id > 0) {
                    return kPalette[static_cast<std::size_t>(id - 1) % kPalette.size()];
                }
            } catch (...) {
            }
        }
        return kPalette[0];
    }

    QString buildStylesheet() {
        return QStringLiteral(R"(
            QMainWindow, QWidget {
                background-color: #1e1e2e;
                color: #cdd6f4;
                font-size: 13px;
            }
            QFrame#HeaderBar {
                background-color: #181825;
                border-bottom: 1px solid #313244;
            }
            QFrame#PanelCard, QFrame#StatCard {
                background-color: #181825;
                border: 1px solid #313244;
                border-radius: 6px;
            }
            QLabel#AppTitle {
                color: #89b4fa;
                font-size: 18px;
                font-weight: bold;
            }
            QLabel#AppSubtitle {
                color: #a6adc8;
                font-size: 12px;
            }
            QLabel#SectionTitle {
                color: #a6adc8;
                font-size: 11px;
                font-weight: bold;
                letter-spacing: 1px;
            }
            QLabel#StatLabel {
                color: #a6adc8;
                font-size: 11px;
            }
            QLabel#StatValue {
                color: #cdd6f4;
                font-size: 18px;
                font-weight: bold;
            }
            QLabel#PromptLabel {
                color: #89b4fa;
                font-weight: bold;
                padding-right: 4px;
            }
            QLabel#StatusPill {
                background-color: #313244;
                color: #a6e3a1;
                border-radius: 4px;
                padding: 3px 8px;
                font-size: 11px;
                font-weight: bold;
            }
            QPlainTextEdit#TerminalOutput {
                background-color: #11111b;
                color: #cdd6f4;
                border: 1px solid #313244;
                border-radius: 5px;
                padding: 8px;
                selection-background-color: #45475a;
            }
            QLineEdit, QSpinBox, QComboBox {
                background-color: #11111b;
                color: #cdd6f4;
                border: 1px solid #45475a;
                border-radius: 5px;
                padding: 4px 8px;
                min-height: 22px;
            }
            QLineEdit:focus, QSpinBox:focus, QComboBox:focus {
                border: 1px solid #89b4fa;
            }
            QComboBox QAbstractItemView {
                background-color: #181825;
                color: #cdd6f4;
                selection-background-color: #313244;
                border: 1px solid #45475a;
            }
            QPushButton {
                background-color: #313244;
                color: #cdd6f4;
                border: 1px solid #45475a;
                border-radius: 5px;
                padding: 5px 12px;
                font-weight: 600;
            }
            QPushButton:hover {
                background-color: #45475a;
            }
            QPushButton:pressed {
                background-color: #585b70;
            }
            QPushButton#PrimaryButton {
                background-color: #89b4fa;
                color: #11111b;
                border: 1px solid #89b4fa;
            }
            QPushButton#PrimaryButton:hover {
                background-color: #b4befe;
            }
            QPushButton#DangerButton {
                color: #f38ba8;
                border: 1px solid #45475a;
            }
            QPushButton#DangerButton:hover {
                background-color: #3b2631;
                border: 1px solid #f38ba8;
            }
            QPushButton#SmallButton {
                padding: 2px 8px;
                font-size: 11px;
            }
            QTabWidget::pane {
                background-color: #181825;
                border: 1px solid #313244;
                border-radius: 6px;
                top: -1px;
            }
            QTabBar::tab {
                background-color: #1e1e2e;
                color: #a6adc8;
                border: 1px solid #313244;
                border-bottom: none;
                border-top-left-radius: 5px;
                border-top-right-radius: 5px;
                padding: 6px 14px;
                margin-right: 3px;
                font-weight: 600;
            }
            QTabBar::tab:selected {
                background-color: #181825;
                color: #89b4fa;
                border-top: 2px solid #89b4fa;
            }
            QTabBar::tab:hover:!selected {
                color: #cdd6f4;
                background-color: #252538;
            }
            QTableWidget {
                background-color: #11111b;
                alternate-background-color: #181825;
                color: #cdd6f4;
                gridline-color: #313244;
                border: 1px solid #313244;
                border-radius: 4px;
                selection-background-color: #313244;
                selection-color: #cdd6f4;
            }
            QHeaderView::section {
                background-color: #242436;
                color: #a6adc8;
                border: none;
                border-bottom: 1px solid #45475a;
                border-right: 1px solid #313244;
                padding: 6px;
                font-weight: bold;
                font-size: 12px;
            }
            QScrollArea {
                background-color: transparent;
                border: none;
            }
            QSplitter::handle {
                background-color: #313244;
            }
            QSplitter::handle:horizontal {
                width: 2px;
                margin: 0 3px;
            }
            QScrollBar:vertical, QScrollBar:horizontal {
                background-color: #181825;
                border: none;
                margin: 0;
            }
            QScrollBar:vertical { width: 10px; }
            QScrollBar:horizontal { height: 10px; }
            QScrollBar::handle {
                background-color: #45475a;
                border-radius: 4px;
                min-height: 24px;
                min-width: 24px;
            }
            QScrollBar::handle:hover { background-color: #585b70; }
            QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        )");
    }

    QTableWidgetItem *makeItem(const QString &text, Qt::Alignment align = Qt::AlignCenter) {
        auto *item = new QTableWidgetItem(text);
        item->setTextAlignment(align);
        return item;
    }
}

class CommandLineEdit : public QLineEdit {
public:
    explicit CommandLineEdit(QWidget *parent = nullptr) : QLineEdit(parent) {}

    void pushHistory(const QString &cmd) {
        const QString trimmed = cmd.trimmed();
        if (trimmed.isEmpty()) return;
        if (history_.empty() || history_.back() != trimmed) {
            history_.push_back(trimmed);
        }
        historyIndex_ = static_cast<int>(history_.size());
    }

protected:
    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Up) {
            if (!history_.empty() && historyIndex_ > 0) {
                --historyIndex_;
                setText(history_[static_cast<std::size_t>(historyIndex_)]);
            }
            return;
        }
        if (event->key() == Qt::Key_Down) {
            if (history_.empty()) return;
            if (historyIndex_ < static_cast<int>(history_.size()) - 1) {
                ++historyIndex_;
                setText(history_[static_cast<std::size_t>(historyIndex_)]);
            } else {
                historyIndex_ = static_cast<int>(history_.size());
                clear();
            }
            return;
        }
        QLineEdit::keyPressEvent(event);
    }

private:
    std::vector<QString> history_;
    int historyIndex_ = 0;
};

class GanttWidget : public QWidget {
public:
    explicit GanttWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMouseTracking(true);
        setMinimumHeight(138);
    }

    void setResult(const ScheduleResult &result) {
        hasResult_ = true;
        result_ = result;
        updateMinimumWidth();
        update();
    }

    void clearResult() {
        hasResult_ = false;
        result_ = {};
        bars_.clear();
        setMinimumWidth(0);
        update();
    }

    QSize sizeHint() const override {
        return {std::max(minimumWidth(), 540), 144};
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);
        p.fillRect(rect(), kCrust);

        bars_.clear();

        if (!hasResult_ || result_.segments.empty()) {
            p.setPen(kOverlay0);
            QFont f = font();
            f.setPointSize(10);
            p.setFont(f);
            p.drawText(rect().adjusted(16, 0, -16, 0), Qt::AlignCenter,
                       "Run an algorithm (e.g. 'run fcfs' or click Run) to render the Gantt chart.");
            return;
        }

        const int padLeft = 20;
        const int padRight = 24;
        const int barTop = 26;
        const int barHeight = 56;
        const double availW = std::max(1.0, static_cast<double>(width() - padLeft - padRight));

        const int n = static_cast<int>(result_.segments.size());
        QFont labelFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        labelFont.setPointSize(10);
        labelFont.setBold(true);
        const QFontMetrics labelFm(labelFont);

        std::vector<double> minWidths(n, 0.0);
        double totalMinW = 0.0;
        double totalDur = 0.0;
        for (int i = 0; i < n; ++i) {
            const auto &seg = result_.segments[i];
            const double dur = std::max(1, seg.end - seg.start);
            const QString qLabel = QString::fromStdString(seg.label);
            minWidths[i] = std::max(38.0, static_cast<double>(labelFm.horizontalAdvance(qLabel) + 16));
            totalMinW += minWidths[i];
            totalDur += dur;
        }

        std::vector<double> widths(n, 0.0);
        if (totalMinW >= availW) {
            widths = minWidths;
        } else {
            std::vector<bool> locked(n, false);
            double remainingW = availW;
            double remainingDur = totalDur;
            bool changed = true;

            while (changed && remainingDur > 0.0 && remainingW > 0.0) {
                changed = false;
                for (int i = 0; i < n; ++i) {
                    if (locked[i]) continue;
                    const double dur = std::max(1, result_.segments[i].end - result_.segments[i].start);
                    const double w = (dur / remainingDur) * remainingW;
                    if (w < minWidths[i]) {
                        locked[i] = true;
                        widths[i] = minWidths[i];
                        remainingW -= minWidths[i];
                        remainingDur -= dur;
                        changed = true;
                    }
                }
            }

            for (int i = 0; i < n; ++i) {
                if (!locked[i]) {
                    const double dur = std::max(1, result_.segments[i].end - result_.segments[i].start);
                    widths[i] = (remainingDur > 0.0 && remainingW > 0.0)
                                    ? (dur / remainingDur) * remainingW
                                    : minWidths[i];
                }
            }
        }

        QFont tickFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        tickFont.setPointSize(9);
        const QFontMetrics tickFm(tickFont);

        double x = padLeft;
        int lastTickRight = -1000;

        for (int i = 0; i < n; ++i) {
            const auto &seg = result_.segments[i];
            const QRectF barRect(x, barTop, widths[i], barHeight);
            bars_.push_back({barRect, seg});

            if (seg.label == "IDLE") {
                p.setPen(QPen(kSurface1, 1));
                p.setBrush(QColor("#242436"));
                p.drawRect(barRect);
                p.setBrush(QBrush(QColor("#3c3e52"), Qt::BDiagPattern));
                p.drawRect(barRect);

                p.setFont(labelFont);
                p.setPen(kSubtext0);
                p.drawText(barRect, Qt::AlignCenter, "IDLE");
            } else {
                const QColor fill = colorForLabel(seg.label);
                p.setPen(QPen(kCrust, 1.5));
                p.setBrush(fill);
                p.drawRect(barRect);

                p.setFont(labelFont);
                p.setPen(kCrust);
                p.drawText(barRect, Qt::AlignCenter, QString::fromStdString(seg.label));
            }

            // Start time tick
            const int tx = static_cast<int>(x);
            p.setPen(kSurface1);
            p.drawLine(tx, barTop + barHeight, tx, barTop + barHeight + 6);

            const QString startStr = QString::number(seg.start);
            const int sw = tickFm.horizontalAdvance(startStr);
            const int drawX = (i == 0) ? tx : tx - sw / 2;
            if (drawX >= lastTickRight + 4) {
                p.setFont(tickFont);
                p.setPen(kSubtext0);
                p.drawText(drawX, barTop + barHeight + 20, startStr);
                lastTickRight = drawX + sw;
            }

            x += widths[i];
        }

        // Final makespan tick
        const int endX = static_cast<int>(x);
        p.setPen(kSurface1);
        p.drawLine(endX, barTop + barHeight, endX, barTop + barHeight + 6);

        const QString endStr = QString::number(result_.segments.back().end);
        const int ew = tickFm.horizontalAdvance(endStr);
        int endDrawX = endX - ew / 2;
        if (endDrawX + ew > width() - 6) {
            endDrawX = width() - ew - 6;
        }
        p.setFont(tickFont);
        p.setPen(kText);
        p.drawText(endDrawX, barTop + barHeight + 20, endStr);

        // Subtle footer caption
        QFont hintFont = font();
        hintFont.setPointSize(9);
        p.setFont(hintFont);
        p.setPen(kOverlay0);
        const QString caption = QString("Segments: %1  |  Hover any block for exact interval")
                                    .arg(result_.segments.size());
        p.drawText(QRectF(padLeft, height() - 24, width() - padLeft - padRight, 20),
                   Qt::AlignLeft | Qt::AlignVCenter, caption);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        const QPoint pos = event->position().toPoint();
        for (const auto &bar : bars_) {
            if (bar.rect.contains(pos)) {
                const int dur = bar.seg.end - bar.seg.start;
                const QString tip = QString("%1  |  %2 -> %3  |  Duration: %4")
                                        .arg(QString::fromStdString(bar.seg.label))
                                        .arg(bar.seg.start)
                                        .arg(bar.seg.end)
                                        .arg(dur);
                QToolTip::showText(event->globalPosition().toPoint(), tip, this);
                return;
            }
        }
        QToolTip::hideText();
    }

private:
    struct BarRect {
        QRectF rect;
        GanttSegment seg;
    };

    void updateMinimumWidth() {
        QFont labelFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        labelFont.setPointSize(10);
        labelFont.setBold(true);
        const QFontMetrics fm(labelFont);

        double totalMin = 44.0;
        for (const auto &seg : result_.segments) {
            totalMin += std::max(38.0, static_cast<double>(fm.horizontalAdvance(QString::fromStdString(seg.label)) + 16));
        }
        setMinimumWidth(std::max(320, static_cast<int>(totalMin)));
    }

    bool hasResult_ = false;
    ScheduleResult result_;
    std::vector<BarRect> bars_;
};

class MainWindow : public QMainWindow {
public:
    MainWindow() {
        setWindowTitle("runq — CPU Scheduling Simulator");
        resize(1280, 780);
        setMinimumSize(960, 620);

        const QFont mono = makeMonoFont();
        buildUi(mono);
        printWelcome();
        refreshProcesses();
        refreshMetrics();
        refreshCompare();
    }

private:
    static QFont makeMonoFont() {
        QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        f.setPointSize(10);
        return f;
    }

    QFrame *makeStatCard(const QString &title, QLabel *&valueOut) {
        auto *card = new QFrame;
        card->setObjectName("StatCard");
        auto *lay = new QVBoxLayout(card);
        lay->setContentsMargins(12, 8, 12, 8);
        lay->setSpacing(2);

        auto *lbl = new QLabel(title);
        lbl->setObjectName("StatLabel");
        valueOut = new QLabel("—");
        valueOut->setObjectName("StatValue");
        lay->addWidget(lbl);
        lay->addWidget(valueOut);
        return card;
    }

    void buildUi(const QFont &mono) {
        auto *central = new QWidget;
        setCentralWidget(central);
        auto *root = new QVBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        // Header bar
        auto *header = new QFrame;
        header->setObjectName("HeaderBar");
        auto *hl = new QHBoxLayout(header);
        hl->setContentsMargins(16, 10, 16, 10);
        hl->setSpacing(10);

        auto *title = new QLabel("runq");
        title->setObjectName("AppTitle");
        title->setFont(mono);
        auto *subtitle = new QLabel("CPU Scheduling Simulator");
        subtitle->setObjectName("AppSubtitle");

        statusLabel_ = new QLabel("Ready");
        statusLabel_->setObjectName("StatusPill");

        hl->addWidget(title);
        hl->addWidget(subtitle);
        hl->addSpacing(8);
        hl->addWidget(statusLabel_);
        hl->addStretch(1);

        algoCombo_ = new QComboBox;
        algoCombo_->addItems({"FCFS", "SJF", "SRTF", "Priority (NP)", "Priority (P)", "RR"});
        algoCombo_->setMinimumWidth(130);

        auto *qLbl = new QLabel("RR q:");
        qLbl->setObjectName("AppSubtitle");
        quantumSpin_ = new QSpinBox;
        quantumSpin_->setRange(1, 1000);
        quantumSpin_->setValue(2);
        quantumSpin_->setToolTip("Time quantum for Round Robin and Compare");

        auto *runBtn = new QPushButton("Run");
        runBtn->setObjectName("PrimaryButton");
        auto *compareBtn = new QPushButton("Compare");
        auto *demoBtn = new QPushButton("Load Demo");
        auto *resetBtn = new QPushButton("Reset");
        resetBtn->setObjectName("DangerButton");

        hl->addWidget(algoCombo_);
        hl->addWidget(qLbl);
        hl->addWidget(quantumSpin_);
        hl->addWidget(runBtn);
        hl->addWidget(compareBtn);
        hl->addWidget(demoBtn);
        hl->addWidget(resetBtn);
        root->addWidget(header);

        // Main splitter
        auto *splitter = new QSplitter(Qt::Horizontal);
        splitter->setChildrenCollapsible(false);

        // Left: Custom Terminal
        auto *termCard = new QFrame;
        termCard->setObjectName("PanelCard");
        auto *termLay = new QVBoxLayout(termCard);
        termLay->setContentsMargins(12, 10, 12, 12);
        termLay->setSpacing(8);

        auto *termTop = new QHBoxLayout;
        auto *termTitle = new QLabel("TERMINAL");
        termTitle->setObjectName("SectionTitle");
        auto *termHint = new QLabel("Up/Down history  ·  help  ·  clear");
        termHint->setObjectName("StatLabel");
        auto *clearBtn = new QPushButton("Clear");
        clearBtn->setObjectName("SmallButton");
        termTop->addWidget(termTitle);
        termTop->addStretch(1);
        termTop->addWidget(termHint);
        termTop->addSpacing(6);
        termTop->addWidget(clearBtn);
        termLay->addLayout(termTop);

        terminalOutput_ = new QPlainTextEdit;
        terminalOutput_->setObjectName("TerminalOutput");
        terminalOutput_->setReadOnly(true);
        terminalOutput_->setFont(mono);
        terminalOutput_->setLineWrapMode(QPlainTextEdit::NoWrap);
        termLay->addWidget(terminalOutput_, 1);

        auto *inputRow = new QHBoxLayout;
        inputRow->setSpacing(6);
        auto *prompt = new QLabel("runq>");
        prompt->setObjectName("PromptLabel");
        prompt->setFont(mono);
        terminalInput_ = new CommandLineEdit;
        terminalInput_->setFont(mono);
        terminalInput_->setPlaceholderText("Type a command (e.g. add process 0 5 2, run fcfs, compare 2)");
        auto *sendBtn = new QPushButton("Send");
        inputRow->addWidget(prompt);
        inputRow->addWidget(terminalInput_, 1);
        inputRow->addWidget(sendBtn);
        termLay->addLayout(inputRow);

        // Right: Visual Workspace
        auto *rightPane = new QWidget;
        auto *rightLay = new QVBoxLayout(rightPane);
        rightLay->setContentsMargins(0, 0, 0, 0);
        rightLay->setSpacing(10);

        // Gantt card
        auto *ganttCard = new QFrame;
        ganttCard->setObjectName("PanelCard");
        auto *ganttLay = new QVBoxLayout(ganttCard);
        ganttLay->setContentsMargins(12, 10, 12, 10);
        ganttLay->setSpacing(8);

        auto *ganttTop = new QHBoxLayout;
        auto *ganttTitle = new QLabel("GANTT CHART");
        ganttTitle->setObjectName("SectionTitle");
        ganttAlgoLabel_ = new QLabel("No run yet");
        ganttAlgoLabel_->setObjectName("StatLabel");
        ganttTop->addWidget(ganttTitle);
        ganttTop->addStretch(1);
        ganttTop->addWidget(ganttAlgoLabel_);
        ganttLay->addLayout(ganttTop);

        ganttWidget_ = new GanttWidget;
        auto *ganttScroll = new QScrollArea;
        ganttScroll->setWidgetResizable(true);
        ganttScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        ganttScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        ganttScroll->setMinimumHeight(156);
        ganttScroll->setWidget(ganttWidget_);
        ganttLay->addWidget(ganttScroll);
        rightLay->addWidget(ganttCard);

        // Summary KPI cards
        auto *statsRow = new QHBoxLayout;
        statsRow->setSpacing(10);
        statsRow->addWidget(makeStatCard("Avg WT", avgWtValue_));
        statsRow->addWidget(makeStatCard("Avg TAT", avgTatValue_));
        statsRow->addWidget(makeStatCard("Makespan", makespanValue_));
        statsRow->addWidget(makeStatCard("Context Switches", csValue_));
        rightLay->addLayout(statsRow);

        // Bottom Tabs
        tabs_ = new QTabWidget;

        // Tab 1: Processes
        auto *procTab = new QWidget;
        auto *procLay = new QVBoxLayout(procTab);
        procLay->setContentsMargins(10, 10, 10, 10);
        procLay->setSpacing(8);

        processTable_ = new QTableWidget(0, 4);
        processTable_->setHorizontalHeaderLabels({"PID", "AT", "BT", "PRI"});
        processTable_->setAlternatingRowColors(true);
        processTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        processTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        processTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        processTable_->verticalHeader()->setVisible(false);
        processTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        procLay->addWidget(processTable_, 1);

        auto *addRow = new QHBoxLayout;
        addRow->setSpacing(6);
        atSpin_ = new QSpinBox;
        atSpin_->setRange(0, 10000);
        btSpin_ = new QSpinBox;
        btSpin_->setRange(1, 10000);
        btSpin_->setValue(4);
        priSpin_ = new QSpinBox;
        priSpin_->setRange(0, 1000);
        auto *addBtn = new QPushButton("+ Add");
        addBtn->setObjectName("PrimaryButton");
        auto *delBtn = new QPushButton("Delete Selected");
        delBtn->setObjectName("DangerButton");

        addRow->addWidget(new QLabel("AT:"));
        addRow->addWidget(atSpin_);
        addRow->addWidget(new QLabel("BT:"));
        addRow->addWidget(btSpin_);
        addRow->addWidget(new QLabel("PRI:"));
        addRow->addWidget(priSpin_);
        addRow->addWidget(addBtn);
        addRow->addStretch(1);
        addRow->addWidget(delBtn);
        procLay->addLayout(addRow);

        // Tab 2: Metrics
        auto *metricsTab = new QWidget;
        auto *metricsLay = new QVBoxLayout(metricsTab);
        metricsLay->setContentsMargins(10, 10, 10, 10);

        metricsTable_ = new QTableWidget(0, 6);
        metricsTable_->setHorizontalHeaderLabels({"PID", "AT", "BT", "CT", "WT", "TAT"});
        metricsTable_->setAlternatingRowColors(true);
        metricsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        metricsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        metricsTable_->verticalHeader()->setVisible(false);
        metricsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        metricsLay->addWidget(metricsTable_, 1);

        // Tab 3: Compare
        auto *compareTab = new QWidget;
        auto *compareLay = new QVBoxLayout(compareTab);
        compareLay->setContentsMargins(10, 10, 10, 10);
        compareLay->setSpacing(6);

        compareTable_ = new QTableWidget(0, 5);
        compareTable_->setHorizontalHeaderLabels({"Algorithm", "Avg WT", "Avg TAT", "Makespan", "CS"});
        compareTable_->setAlternatingRowColors(true);
        compareTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        compareTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        compareTable_->verticalHeader()->setVisible(false);
        compareTable_->horizontalHeader()->setMinimumSectionSize(76);
        compareTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        for (int c = 1; c < 5; ++c) {
            compareTable_->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
        }
        compareLay->addWidget(compareTable_, 1);

        auto *cmpHint = new QLabel("Lowest Avg WT row(s) are highlighted in green.");
        cmpHint->setObjectName("StatLabel");
        compareLay->addWidget(cmpHint);

        tabs_->addTab(procTab, "Processes");
        tabs_->addTab(metricsTab, "Metrics");
        tabs_->addTab(compareTab, "Compare");
        rightLay->addWidget(tabs_, 1);

        // Add panes to splitter
        auto *leftWrap = new QWidget;
        auto *lw = new QVBoxLayout(leftWrap);
        lw->setContentsMargins(12, 12, 4, 12);
        lw->addWidget(termCard);

        auto *rightWrap = new QWidget;
        auto *rw = new QVBoxLayout(rightWrap);
        rw->setContentsMargins(4, 12, 12, 12);
        rw->addWidget(rightPane);

        splitter->addWidget(leftWrap);
        splitter->addWidget(rightWrap);
        splitter->setStretchFactor(0, 5);
        splitter->setStretchFactor(1, 5);
        splitter->setSizes({610, 670});
        root->addWidget(splitter, 1);

        // Connections
        connect(terminalInput_, &QLineEdit::returnPressed, this, [this]() {
            const QString line = terminalInput_->text();
            terminalInput_->clear();
            submitCommand(line, true);
        });
        connect(sendBtn, &QPushButton::clicked, this, [this]() {
            const QString line = terminalInput_->text();
            terminalInput_->clear();
            submitCommand(line, true);
        });
        connect(clearBtn, &QPushButton::clicked, this, [this]() {
            terminalOutput_->clear();
        });
        connect(runBtn, &QPushButton::clicked, this, [this]() {
            static const QStringList cmds = {
                "run fcfs", "run sjf", "run srtf", "run priority", "run priority-p"
            };
            const int idx = algoCombo_->currentIndex();
            const QString cmd = (idx == 5)
                                    ? QString("run rr %1").arg(quantumSpin_->value())
                                    : cmds[idx];
            submitCommand(cmd, false);
        });
        connect(compareBtn, &QPushButton::clicked, this, [this]() {
            submitCommand(QString("compare %1").arg(quantumSpin_->value()), false);
        });
        connect(demoBtn, &QPushButton::clicked, this, [this]() {
            submitCommand("reset processes", false);
            submitCommand("add process 0 5 2", false);
            submitCommand("add process 2 3 1", false);
            submitCommand("add process 1 5 3", false);
            submitCommand("display processes", false);
            appendText("Demo loaded. Pick an algorithm and click Run, or click Compare.\n\n", kOverlay0);
            tabs_->setCurrentIndex(0);
        });
        connect(resetBtn, &QPushButton::clicked, this, [this]() {
            submitCommand("reset processes", false);
        });
        connect(addBtn, &QPushButton::clicked, this, [this]() {
            const QString cmd = QString("add process %1 %2 %3")
                                    .arg(atSpin_->value())
                                    .arg(btSpin_->value())
                                    .arg(priSpin_->value());
            submitCommand(cmd, false);
        });
        connect(delBtn, &QPushButton::clicked, this, [this]() {
            const int row = processTable_->currentRow();
            if (row < 0) return;
            const auto *pidItem = processTable_->item(row, 0);
            if (!pidItem) return;
            submitCommand("delete process " + pidItem->text(), false);
        });
    }

    void printWelcome() {
        appendText("runq ready — interactive CPU Scheduling Simulator\n", kBlue, true);
        appendText("Type 'help' for commands, 'clear' to clear terminal, or click Load Demo.\n\n", kOverlay0);
    }

    void appendText(const QString &text, const QColor &color, bool bold = false) {
        QTextCursor cursor = terminalOutput_->textCursor();
        cursor.movePosition(QTextCursor::End);
        QTextCharFormat fmt;
        fmt.setForeground(QBrush(color));
        if (bold) {
            fmt.setFontWeight(QFont::Bold);
        }
        cursor.insertText(text, fmt);
        terminalOutput_->setTextCursor(cursor);
        terminalOutput_->ensureCursorVisible();
    }

    void setStatus(const QString &text, const QColor &color) {
        statusLabel_->setText(text);
        statusLabel_->setStyleSheet(
            QString("background-color: #313244; color: %1; border-radius: 4px; "
                    "padding: 3px 8px; font-size: 11px; font-weight: bold;")
                .arg(color.name()));
    }

    void submitCommand(const QString &rawLine, bool fromInput) {
        const QString trimmed = rawLine.trimmed();
        if (trimmed.isEmpty()) return;

        if (fromInput) {
            terminalInput_->pushHistory(trimmed);
        }

        if (trimmed.compare("clear", Qt::CaseInsensitive) == 0) {
            terminalOutput_->clear();
            return;
        }

        appendText("runq> ", kBlue, true);
        appendText(trimmed + "\n", kText);

        const CommandResult res = engine_.execute(trimmed.toStdString());
        if (!res.text.empty()) {
            const QColor outColor = res.isError ? kRed : kText;
            appendText(QString::fromStdString(res.text) + "\n\n", outColor);
        } else {
            appendText("\n", kText);
        }

        if (res.shouldExit) {
            close();
            return;
        }

        if (res.isError) return;

        const QStringList parts = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        const QString verb = parts.isEmpty() ? QString() : parts[0].toLower();

        if (verb == "add" || verb == "delete" || verb == "modify") {
            refreshProcesses();
            if (engine_.scheduler().hasLastResult()) {
                setStatus("Modified — re-run to update chart", kPeach);
            } else {
                setStatus(QString("%1 process(es)").arg(engine_.scheduler().processes().size()), kGreen);
            }
        } else if (verb == "display") {
            refreshProcesses();
            tabs_->setCurrentIndex(0);
        } else if (verb == "reset") {
            refreshProcesses();
            refreshMetrics();
            refreshCompare();
            setStatus("Ready", kGreen);
        } else if (verb == "run") {
            refreshMetrics();
            tabs_->setCurrentIndex(1);
            const QString algoName = QString::fromStdString(engine_.scheduler().lastResult().algorithmName);
            setStatus("Showing " + algoName, kBlue);
        } else if (verb == "compare") {
            refreshCompare();
            tabs_->setCurrentIndex(2);
            setStatus("Comparison updated", kGreen);
        }
    }

    void refreshProcesses() {
        const auto &procs = engine_.scheduler().processes();
        processTable_->setRowCount(static_cast<int>(procs.size()));
        for (int i = 0; i < static_cast<int>(procs.size()); ++i) {
            const auto &p = procs[static_cast<std::size_t>(i)];
            auto *pidItem = makeItem(QString::fromStdString(p.pid()));
            pidItem->setForeground(QBrush(colorForLabel(p.pid())));
            QFont boldFont = pidItem->font();
            boldFont.setBold(true);
            pidItem->setFont(boldFont);

            processTable_->setItem(i, 0, pidItem);
            processTable_->setItem(i, 1, makeItem(QString::number(p.arrivalTime)));
            processTable_->setItem(i, 2, makeItem(QString::number(p.burstTime)));
            processTable_->setItem(i, 3, makeItem(QString::number(p.priority)));
        }
    }

    void refreshMetrics() {
        const auto &sched = engine_.scheduler();
        if (!sched.hasLastResult()) {
            ganttWidget_->clearResult();
            ganttAlgoLabel_->setText("No run yet");
            metricsTable_->setRowCount(0);
            avgWtValue_->setText("—");
            avgTatValue_->setText("—");
            makespanValue_->setText("—");
            csValue_->setText("—");
            return;
        }

        const auto &res = sched.lastResult();
        ganttWidget_->setResult(res);
        ganttAlgoLabel_->setText(QString::fromStdString(res.algorithmName));

        avgWtValue_->setText(QString::number(res.avgWaitingTime, 'f', 2));
        avgTatValue_->setText(QString::number(res.avgTurnaroundTime, 'f', 2));
        makespanValue_->setText(QString::number(res.makespan));
        csValue_->setText(QString::number(res.contextSwitches));

        metricsTable_->setRowCount(static_cast<int>(res.metrics.size()));
        for (int i = 0; i < static_cast<int>(res.metrics.size()); ++i) {
            const auto &m = res.metrics[static_cast<std::size_t>(i)];
            auto *pidItem = makeItem(QString::fromStdString(m.pid));
            pidItem->setForeground(QBrush(colorForLabel(m.pid)));
            QFont boldFont = pidItem->font();
            boldFont.setBold(true);
            pidItem->setFont(boldFont);

            metricsTable_->setItem(i, 0, pidItem);
            metricsTable_->setItem(i, 1, makeItem(QString::number(m.arrivalTime)));
            metricsTable_->setItem(i, 2, makeItem(QString::number(m.burstTime)));
            metricsTable_->setItem(i, 3, makeItem(QString::number(m.completionTime)));
            metricsTable_->setItem(i, 4, makeItem(QString::number(m.waitingTime)));
            metricsTable_->setItem(i, 5, makeItem(QString::number(m.turnaroundTime)));
        }
    }

    void refreshCompare() {
        const auto &list = engine_.scheduler().lastCompare();
        compareTable_->setRowCount(static_cast<int>(list.size()));
        if (list.empty()) return;

        double bestWt = list[0].avgWaitingTime;
        for (const auto &r : list) {
            if (r.avgWaitingTime < bestWt) {
                bestWt = r.avgWaitingTime;
            }
        }

        const QColor bestBg("#1e3329");
        for (int i = 0; i < static_cast<int>(list.size()); ++i) {
            const auto &r = list[static_cast<std::size_t>(i)];
            const bool isBest = (r.avgWaitingTime <= bestWt + 1e-9);

            auto *algoItem = makeItem(QString::fromStdString(r.algorithmName),
                                      Qt::AlignLeft | Qt::AlignVCenter);
            auto *wtItem = makeItem(QString::number(r.avgWaitingTime, 'f', 2));
            auto *tatItem = makeItem(QString::number(r.avgTurnaroundTime, 'f', 2));
            auto *msItem = makeItem(QString::number(r.makespan));
            auto *csItem = makeItem(QString::number(r.contextSwitches));

            if (isBest) {
                QFont bf = wtItem->font();
                bf.setBold(true);
                wtItem->setFont(bf);
                algoItem->setFont(bf);
                for (auto *it : {algoItem, wtItem, tatItem, msItem, csItem}) {
                    it->setBackground(QBrush(bestBg));
                }
                algoItem->setForeground(QBrush(kGreen));
                wtItem->setForeground(QBrush(kGreen));
            }

            compareTable_->setItem(i, 0, algoItem);
            compareTable_->setItem(i, 1, wtItem);
            compareTable_->setItem(i, 2, tatItem);
            compareTable_->setItem(i, 3, msItem);
            compareTable_->setItem(i, 4, csItem);
        }
    }

    Engine engine_;

    QLabel *statusLabel_ = nullptr;
    QComboBox *algoCombo_ = nullptr;
    QSpinBox *quantumSpin_ = nullptr;

    QPlainTextEdit *terminalOutput_ = nullptr;
    CommandLineEdit *terminalInput_ = nullptr;

    GanttWidget *ganttWidget_ = nullptr;
    QLabel *ganttAlgoLabel_ = nullptr;
    QLabel *avgWtValue_ = nullptr;
    QLabel *avgTatValue_ = nullptr;
    QLabel *makespanValue_ = nullptr;
    QLabel *csValue_ = nullptr;

    QTabWidget *tabs_ = nullptr;
    QTableWidget *processTable_ = nullptr;
    QTableWidget *metricsTable_ = nullptr;
    QTableWidget *compareTable_ = nullptr;
    QSpinBox *atSpin_ = nullptr;
    QSpinBox *btSpin_ = nullptr;
    QSpinBox *priSpin_ = nullptr;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(buildStylesheet());

    MainWindow window;
    window.show();
    return app.exec();
}