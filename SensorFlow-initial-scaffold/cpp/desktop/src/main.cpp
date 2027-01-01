
#include <QApplication>
#include <QIcon>
#include "button_icons.hpp"
#include "audio_waveform_widget.hpp"
#include <QWidget>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QClipboard>
#include <QFileDialog>
#include <QSaveFile>
#include <QMessageBox>
#include <QTextStream>
#include <QTextCursor>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QByteArray>
#include <QTimer>
#include <QHostAddress>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/icons/sensorflow_voice.png"));

    QWidget window;
    window.setWindowIcon(app.windowIcon());

    window.setWindowTitle("SensorFlow Voice v0.1");
    window.resize(900, 740);
    window.setMinimumSize(640, 480);

    // ========================================
    // USER INTERFACE
    // ========================================

    QLabel titleLabel("SensorFlow Voice");
    QLabel subtitleLabel("Personal Dictation Workspace");
    QLabel statusLabel("ReSpeaker: Disconnected");
    QLabel languageLabel("Language:");
    QLabel editorLabel("Transcription");
    QLabel counterLabel("Words: 0");
    QLabel footerLabel("SensorFlow Engine | v0.1.0");

    QComboBox languageSelector;

    languageSelector.addItem("Polish (PL)", "pl");
    languageSelector.addItem("English (EN)", "en");

    sensorflow::ui::AudioWaveformWidget waveform;

    QTextEdit textEditor;

    textEditor.setPlaceholderText(
        "Your dictated text will appear here..."
    );

    textEditor.setAcceptRichText(false);

    QPushButton connectButton("Connect");
    QPushButton startButton("Start Dictation");
    QPushButton stopButton("Stop Dictation");
    QPushButton copyButton("Copy Text");
    QPushButton saveButton("Save Text");
    QPushButton clearButton("Clear Text");

    using sensorflow::ui::ButtonSymbol;
    using sensorflow::ui::setButtonIcon;

    setButtonIcon(connectButton, ButtonSymbol::Connect);
    setButtonIcon(startButton, ButtonSymbol::Microphone);
    setButtonIcon(stopButton, ButtonSymbol::Stop);
    setButtonIcon(copyButton, ButtonSymbol::Copy);
    setButtonIcon(saveButton, ButtonSymbol::Save);
    setButtonIcon(clearButton, ButtonSymbol::Clear);


    startButton.setEnabled(false);
    stopButton.setEnabled(false);

    // ========================================
    // NETWORK COMPONENTS
    // ========================================

    QTcpSocket socket;
    QByteArray receiveBuffer;

    QString serverState = "disconnected";
    bool protocolReady = false;

    QTimer connectionTimer;
    connectionTimer.setSingleShot(true);

    // ========================================
    // LAYOUT
    // ========================================

    auto* mainLayout = new QVBoxLayout(&window);

    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(14);

    auto* connectionLayout = new QHBoxLayout();

    connectionLayout->addWidget(&statusLabel);
    connectionLayout->addWidget(&connectButton);
    connectionLayout->addStretch();
    connectionLayout->addWidget(&languageLabel);
    connectionLayout->addWidget(&languageSelector);

    auto* editorHeaderLayout = new QHBoxLayout();

    editorHeaderLayout->addWidget(&editorLabel);
    editorHeaderLayout->addStretch();
    editorHeaderLayout->addWidget(&counterLabel);

    auto* dictationLayout = new QHBoxLayout();

    dictationLayout->addWidget(&startButton);
    dictationLayout->addWidget(&stopButton);

    auto* documentLayout = new QHBoxLayout();

    documentLayout->addWidget(&copyButton);
    documentLayout->addWidget(&saveButton);
    documentLayout->addWidget(&clearButton);

    mainLayout->addWidget(&titleLabel);
    mainLayout->addWidget(&subtitleLabel);
    mainLayout->addLayout(connectionLayout);
    mainLayout->addWidget(&waveform);
    mainLayout->addLayout(editorHeaderLayout);
    mainLayout->addWidget(&textEditor, 1);
    mainLayout->addLayout(dictationLayout);
    mainLayout->addLayout(documentLayout);
    mainLayout->addWidget(&footerLabel);

    // ========================================
    // STYLESHEET
    // ========================================

    titleLabel.setObjectName("titleLabel");
    subtitleLabel.setObjectName("subtitleLabel");
    statusLabel.setObjectName("statusLabel");
    footerLabel.setObjectName("footerLabel");
    startButton.setObjectName("startButton");

    window.setStyleSheet(R"(

        QWidget {
            background-color: #171b22;
            color: #e5e7eb;
            font-family: "Segoe UI";
            font-size: 14px;
        }

        QLabel#titleLabel {
            font-size: 30px;
            font-weight: bold;
        }

        QLabel#subtitleLabel {
            color: #94a3b8;
            font-size: 15px;
        }

        QLabel#footerLabel {
            color: #94a3b8;
            font-size: 12px;
        }

        QTextEdit {
            background-color: #101319;
            border: 1px solid #374151;
            border-radius: 8px;
            padding: 14px;
            font-size: 17px;
            selection-background-color: #2563eb;
        }

        QPushButton {
            background-color: #293241;
            border: 1px solid #475569;
            border-radius: 7px;
            padding: 12px;
            min-height: 24px;
        }

        QPushButton:hover {
            background-color: #374151;
        }

        QPushButton:pressed {
            background-color: #1e293b;
        }

        QPushButton#startButton {
            background-color: #2563eb;
        }

        QPushButton:disabled,
        QPushButton#startButton:disabled {
            background-color: #202630;
            color: #64748b;
        }

        QComboBox {
            background-color: #293241;
            border: 1px solid #475569;
            border-radius: 5px;
            padding: 8px;
            min-width: 130px;
        }

    )");

    // ========================================
    // STATE MANAGEMENT
    // ========================================

    auto updateControls = [&]()
    {
        const bool connected =
            socket.state() == QAbstractSocket::ConnectedState;

        const bool disconnected =
            socket.state() == QAbstractSocket::UnconnectedState;

        const bool idle =
            connected && protocolReady &&
            serverState == "idle";

        const bool active =
            connected && protocolReady &&
            (
                serverState == "loading" ||
                serverState == "recording"
            );

        waveform.setActive(
            connected && protocolReady &&
            serverState == "recording"
        );

        connectButton.setEnabled(disconnected);
        startButton.setEnabled(idle);
        stopButton.setEnabled(active);
        languageSelector.setEnabled(idle || disconnected);

        clearButton.setEnabled(disconnected || idle);
    };

    auto sendMessage = [&](const QJsonObject& message)
    {
        if (
            socket.state() !=
            QAbstractSocket::ConnectedState
        ) {
            footerLabel.setText("Server is disconnected.");
            return false;
        }

        QByteArray data =
            QJsonDocument(message).toJson(
                QJsonDocument::Compact
            );

        data.append('\n');

        if (socket.write(data) != data.size()) {
            footerLabel.setText("Network write failed.");
            socket.abort();
            return false;
        }

        return true;
    };

    // ========================================
    // SERVER CONNECTION
    // ========================================

    QObject::connect(
        &connectButton,
        &QPushButton::clicked,
        &window,
        [&]()
        {
            receiveBuffer.clear();
            protocolReady = false;
            serverState = "connecting";

            statusLabel.setText("ReSpeaker: Connecting...");
            statusLabel.setStyleSheet("color: #fbbf24;");

            connectButton.setEnabled(false);

            socket.connectToHost(
                QHostAddress::LocalHost,
                8765
            );

            connectionTimer.start(10000);
        }
    );

    QObject::connect(
        &connectionTimer,
        &QTimer::timeout,
        &window,
        [&]()
        {
            if (!protocolReady) {
                socket.abort();
                footerLabel.setText(
                    "Server connection or handshake timed out."
                );
                updateControls();
            }
        }
    );

    QObject::connect(
        &socket,
        &QTcpSocket::connected,
        &window,
        [&]()
        {
            statusLabel.setText(
                "ReSpeaker: Verifying server..."
            );

            footerLabel.setText(
                "TCP connection established."
            );

            updateControls();
        }
    );

    QObject::connect(
        &socket,
        &QTcpSocket::disconnected,
        &window,
        [&]()
        {
            const bool interrupted =
                serverState == "recording" ||
                serverState == "loading" ||
                serverState == "stopping";

            connectionTimer.stop();
            protocolReady = false;
            serverState = "disconnected";
            receiveBuffer.clear();

            statusLabel.setText(
                "ReSpeaker: Disconnected"
            );

            statusLabel.setStyleSheet(
                "color: #fbbf24;"
            );

            footerLabel.setText(
                interrupted
                ? "Session interrupted. Final text may be missing."
                : "Disconnected. Existing text preserved."
            );

            updateControls();
        }
    );

    QObject::connect(
        &socket,
        &QTcpSocket::errorOccurred,
        &window,
        [&](QAbstractSocket::SocketError)
        {
            footerLabel.setText(
                "Network error: " + socket.errorString()
            );

            updateControls();
        }
    );

    // ========================================
    // START DICTATION
    // ========================================

    QObject::connect(
        &startButton,
        &QPushButton::clicked,
        &window,
        [&]()
        {
            QJsonObject message;

            message["type"] = "start";
            message["audio_levels"] = true;

            message["language"] =
                languageSelector.currentData().toString();

            if (sendMessage(message)) {
                serverState = "loading";

                footerLabel.setText(
                    "Starting speech recognition..."
                );

                updateControls();
            }
        }
    );

    // ========================================
    // STOP DICTATION
    // ========================================

    QObject::connect(
        &stopButton,
        &QPushButton::clicked,
        &window,
        [&]()
        {
            QJsonObject message;

            message["type"] = "stop";

            if (sendMessage(message)) {
                serverState = "stopping";

                footerLabel.setText(
                    "Finishing transcription..."
                );

                updateControls();
            }
        }
    );

    // ========================================
    // RECEIVE JSON LINES
    // ========================================

    QObject::connect(
        &socket,
        &QTcpSocket::readyRead,
        &window,
        [&]()
        {
            receiveBuffer.append(socket.readAll());

            constexpr qsizetype maxMessageSize = 65536;

            while (true) {

                const qsizetype newline =
                    receiveBuffer.indexOf('\n');

                if (newline < 0) {
                    break;
                }

                if (newline > maxMessageSize) {
                    socket.abort();
                    footerLabel.setText(
                        "Protocol error: oversized message."
                    );
                    return;
                }

                const QByteArray line =
                    receiveBuffer.left(newline);

                receiveBuffer.remove(0, newline + 1);

                QJsonParseError parseError;

                const QJsonDocument document =
                    QJsonDocument::fromJson(
                        line,
                        &parseError
                    );

                if (
                    parseError.error !=
                    QJsonParseError::NoError ||
                    !document.isObject()
                ) {
                    socket.abort();
                    footerLabel.setText(
                        "Protocol error: invalid JSON."
                    );
                    return;
                }

                const QJsonObject message =
                    document.object();

                const QString type =
                    message.value("type").toString();

                if (!protocolReady) {

                    if (
                        type != "status" ||
                        message.value("state").toString()
                            != "idle" ||
                        message.value("protocol").toInt()
                            != 1
                    ) {
                        socket.abort();
                        footerLabel.setText(
                            "Unsupported server protocol."
                        );
                        return;
                    }

                    protocolReady = true;
                    connectionTimer.stop();
                }

                // Server state

                if (type == "status") {

                    const QString incomingState =
                        message.value("state").toString();

                    if (
                        serverState != "stopping" ||
                        incomingState == "idle" ||
                        incomingState == "failed"
                    ) {
                        serverState = incomingState;
                    }

                    if (serverState == "idle") {

                        statusLabel.setText(
                            "ReSpeaker: Connected"
                        );

                        statusLabel.setStyleSheet(
                            "color: #4ade80;"
                        );

                    } else if (serverState == "loading") {

                        statusLabel.setText(
                            "Whisper: Loading..."
                        );

                        statusLabel.setStyleSheet(
                            "color: #fbbf24;"
                        );

                    } else if (serverState == "recording") {

                        statusLabel.setText(
                            "ReSpeaker: Recording"
                        );

                        statusLabel.setStyleSheet(
                            "color: #4ade80;"
                        );

                    } else if (serverState == "stopping") {

                        statusLabel.setText(
                            "Whisper: Finalizing..."
                        );

                        statusLabel.setStyleSheet(
                            "color: #fbbf24;"
                        );

                    } else if (serverState == "failed") {

                        statusLabel.setText(
                            "Voice Server: Failed"
                        );

                        statusLabel.setStyleSheet(
                            "color: #f87171;"
                        );
                    }

                    updateControls();
                }

                // Audio waveform

                else if (type == "audio_levels") {
                    if (
                        serverState == "recording" &&
                        message.value("frame_ms").toInt() == 32
                    ) {
                        waveform.appendLevels(
                            message.value("levels").toArray()
                        );
                    }
                }

                // Transcription

                else if (type == "transcription") {

                    const QString text =
                        message.value("text")
                            .toString()
                            .trimmed();

                    if (!text.isEmpty()) {

                        QTextCursor cursor(
                            textEditor.document()
                        );

                        cursor.movePosition(
                            QTextCursor::End
                        );

                        const QString existingText =
                            textEditor.toPlainText();

                        if (
                            !existingText.isEmpty() &&
                            !existingText.back().isSpace()
                        ) {
                            cursor.insertText(" ");
                        }

                        cursor.insertText(text);

                        textEditor.ensureCursorVisible();
                    }

                    footerLabel.setText(
                        QString("Segment %1 | ASR: %2 s")
                            .arg(
                                message.value("segment_id")
                                    .toInt()
                            )
                            .arg(
                                message.value(
                                    "inference_time_s"
                                ).toDouble(),
                                0,
                                'f',
                                2
                            )
                    );
                }

                // Session summary

                else if (type == "summary") {

                    const int completed =
                        message.value(
                            "segments_completed"
                        ).toInt();

                    const int dropped =
                        message.value(
                            "segments_dropped"
                        ).toInt();

                    const int errors =
                        message.value("errors").toInt();

                    footerLabel.setText(
                        QString(
                            "Session: %1 processed | "
                            "%2 dropped | %3 errors"
                        )
                        .arg(completed)
                        .arg(dropped)
                        .arg(errors)
                    );
                }

                // Error handling

                else if (
                    type == "error" ||
                    type == "overload"
                ) {
                    footerLabel.setText(
                        "Server error: " +
                        message.value("message").toString()
                    );
                }
            }

            if (receiveBuffer.size() > maxMessageSize) {
                socket.abort();
                footerLabel.setText(
                    "Protocol buffer limit exceeded."
                );
            }
        }
    );

    // ========================================
    // COPY TEXT
    // ========================================

    QObject::connect(
        &copyButton,
        &QPushButton::clicked,
        &window,
        [&]()
        {
            QApplication::clipboard()->setText(
                textEditor.toPlainText()
            );

            footerLabel.setText(
                "Text copied to clipboard."
            );
        }
    );

    // ========================================
    // SAVE TEXT
    // ========================================

    QObject::connect(
        &saveButton,
        &QPushButton::clicked,
        &window,
        [&]()
        {
            QString fileName =
                QFileDialog::getSaveFileName(
                    &window,
                    "Save transcription",
                    "sensorflow_notes.txt",
                    "Text files (*.txt)"
                );

            if (fileName.isEmpty()) {
                return;
            }

            if (
                !fileName.endsWith(
                    ".txt",
                    Qt::CaseInsensitive
                )
            ) {
                fileName += ".txt";
            }

            QSaveFile file(fileName);

            if (
                !file.open(
                    QIODevice::WriteOnly |
                    QIODevice::Text
                )
            ) {
                QMessageBox::warning(
                    &window,
                    "Save error",
                    file.errorString()
                );

                return;
            }

            QTextStream stream(&file);

            stream << textEditor.toPlainText();
            stream.flush();

            if (
                stream.status() != QTextStream::Ok
            ) {
                file.cancelWriting();

                QMessageBox::warning(
                    &window,
                    "Save error",
                    "Could not write complete text."
                );

                return;
            }

            if (!file.commit()) {
                QMessageBox::warning(
                    &window,
                    "Save error",
                    file.errorString()
                );

                return;
            }

            footerLabel.setText(
                "Text saved successfully."
            );
        }
    );

    // ========================================
    // CLEAR TEXT
    // ========================================

    QObject::connect(
        &clearButton,
        &QPushButton::clicked,
        &window,
        [&]()
        {
            if (textEditor.toPlainText().isEmpty()) {
                return;
            }

            const auto answer =
                QMessageBox::question(
                    &window,
                    "Clear text",
                    "Do you want to delete the current text?",
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No
                );

            if (answer == QMessageBox::Yes) {
                textEditor.clear();

                footerLabel.setText(
                    "Editor cleared."
                );
            }
        }
    );

    // ========================================
    // WORD COUNTER
    // ========================================

    QObject::connect(
        &textEditor,
        &QTextEdit::textChanged,
        &window,
        [&]()
        {
            const QString text =
                textEditor.toPlainText().simplified();

            const auto wordCount =
                text.isEmpty()
                    ? 0
                    : text.count(' ') + 1;

            counterLabel.setText(
                QString("Words: %1").arg(wordCount)
            );
        }
    );

    // ========================================
    // APPLICATION START
    // ========================================

    updateControls();

    window.show();

    const int exitCode = app.exec();

    socket.blockSignals(true);
    socket.abort();

    return exitCode;
}
