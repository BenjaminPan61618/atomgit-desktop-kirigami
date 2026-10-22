#pragma once

#include <QObject>
#include <QString>

class QQuickTextDocument;
class QTextDocument;
class CodeHighlighter;

/**
 * Attaches a QSyntaxHighlighter to a QML TextArea's document.
 *
 * The source view needs exact whitespace and selection behaviour, which a
 * rich-text string cannot provide, so the highlighting is applied directly to
 * the QTextDocument instead of producing HTML.
 */
class SyntaxHighlighter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY documentChanged)
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)

public:
    explicit SyntaxHighlighter(QObject *parent = nullptr);
    ~SyntaxHighlighter() override;

    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *document);

    // File path used to pick the language; an empty path disables highlighting.
    QString path() const { return m_path; }
    void setPath(const QString &path);

    // Dark palettes are used when the application theme is dark.
    bool dark() const { return m_dark; }
    void setDark(bool dark);

    static QString languageForPath(const QString &path);

signals:
    void documentChanged();
    void pathChanged();
    void darkChanged();

private:
    void reattach();

    QQuickTextDocument *m_document = nullptr;
    QTextDocument *m_textDocument = nullptr;
    CodeHighlighter *m_highlighter = nullptr;
    QString m_path;
    bool m_dark = false;
};
