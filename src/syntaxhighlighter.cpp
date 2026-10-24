#include "syntaxhighlighter.h"

#include <QColor>
#include <QFileInfo>
#include <QFont>
#include <QHash>
#include <QQuickTextDocument>
#include <QSet>
#include <QStringList>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QTextDocument>

namespace {

struct LanguageSpec {
    QString name;
    bool blockComments = true;
    bool tripleQuotes = false;
    bool preprocessor = false;
    bool keyValue = false;   // key: value / key = value files
    bool capitalizedTypes = false;
    QStringList lineComments;
    QSet<QString> keywords;
    QSet<QString> types;
};

QSet<QString> setOf(const QStringList &words)
{
    QSet<QString> set;
    for (const QString &w : words)
        set.insert(w);
    return set;
}

QSet<QString> commonKeywords()
{
    return setOf({
        QStringLiteral("if"), QStringLiteral("else"), QStringLiteral("for"),
        QStringLiteral("while"), QStringLiteral("do"), QStringLiteral("switch"),
        QStringLiteral("case"), QStringLiteral("default"), QStringLiteral("break"),
        QStringLiteral("continue"), QStringLiteral("return"), QStringLiteral("class"),
        QStringLiteral("struct"), QStringLiteral("enum"), QStringLiteral("union"),
        QStringLiteral("namespace"), QStringLiteral("public"), QStringLiteral("private"),
        QStringLiteral("protected"), QStringLiteral("static"), QStringLiteral("const"),
        QStringLiteral("final"), QStringLiteral("void"), QStringLiteral("new"),
        QStringLiteral("delete"), QStringLiteral("try"), QStringLiteral("catch"),
        QStringLiteral("throw"), QStringLiteral("throws"), QStringLiteral("finally"),
        QStringLiteral("import"), QStringLiteral("package"), QStringLiteral("using"),
        QStringLiteral("var"), QStringLiteral("let"), QStringLiteral("def"),
        QStringLiteral("function"), QStringLiteral("in"), QStringLiteral("is"),
        QStringLiteral("null"), QStringLiteral("true"), QStringLiteral("false"),
        QStringLiteral("this"), QStringLiteral("super"), QStringLiteral("extends"),
        QStringLiteral("implements"), QStringLiteral("interface"), QStringLiteral("abstract"),
        QStringLiteral("async"), QStringLiteral("await"), QStringLiteral("yield"),
        QStringLiteral("override"), QStringLiteral("extern"), QStringLiteral("typedef"),
        QStringLiteral("template"), QStringLiteral("typename"), QStringLiteral("operator"),
        QStringLiteral("virtual"), QStringLiteral("inline"), QStringLiteral("constexpr"),
        QStringLiteral("auto"), QStringLiteral("sizeof"), QStringLiteral("goto"),
        QStringLiteral("with"), QStringLiteral("lambda"), QStringLiteral("assert"),
        QStringLiteral("raise"), QStringLiteral("except"), QStringLiteral("pass"),
        QStringLiteral("global"), QStringLiteral("nonlocal"), QStringLiteral("defer"),
        QStringLiteral("go"), QStringLiteral("chan"), QStringLiteral("select"),
        QStringLiteral("range"), QStringLiteral("map"), QStringLiteral("impl"),
        QStringLiteral("trait"), QStringLiteral("mod"), QStringLiteral("pub"),
        QStringLiteral("mut"), QStringLiteral("match"), QStringLiteral("fn"),
        QStringLiteral("loop"), QStringLiteral("where"), QStringLiteral("dyn"),
        QStringLiteral("unsafe"), QStringLiteral("crate"), QStringLiteral("require"),
        QStringLiteral("module"), QStringLiteral("lambda_"), QStringLiteral("self"),
    });
}

QStringList cLikeKeywords()
{
    return {
        QStringLiteral("alignas"), QStringLiteral("alignof"), QStringLiteral("and"),
        QStringLiteral("and_eq"), QStringLiteral("asm"), QStringLiteral("bitand"),
        QStringLiteral("bitor"), QStringLiteral("bool"), QStringLiteral("compl"),
        QStringLiteral("concept"), QStringLiteral("const_cast"), QStringLiteral("co_await"),
        QStringLiteral("co_return"), QStringLiteral("co_yield"), QStringLiteral("decltype"),
        QStringLiteral("dynamic_cast"), QStringLiteral("explicit"), QStringLiteral("export"),
        QStringLiteral("friend"), QStringLiteral("mutable"), QStringLiteral("noexcept"),
        QStringLiteral("not"), QStringLiteral("not_eq"), QStringLiteral("nullptr"),
        QStringLiteral("or"), QStringLiteral("or_eq"), QStringLiteral("register"),
        QStringLiteral("reinterpret_cast"), QStringLiteral("static_assert"),
        QStringLiteral("static_cast"), QStringLiteral("thread_local"), QStringLiteral("typeid"),
        QStringLiteral("volatile"), QStringLiteral("wchar_t"), QStringLiteral("xor"),
        QStringLiteral("xor_eq"), QStringLiteral("foreach"), QStringLiteral("when"),
        QStringLiteral("suspend"), QStringLiteral("fun"), QStringLiteral("val"),
        QStringLiteral("object"), QStringLiteral("companion"), QStringLiteral("data"),
        QStringLiteral("sealed"), QStringLiteral("init"), QStringLiteral("internal"),
        QStringLiteral("open"), QStringLiteral("lateinit"), QStringLiteral("out"),
        QStringLiteral("typealias"), QStringLiteral("reified"), QStringLiteral("infix"),
        QStringLiteral("println"), QStringLiteral("print"), QStringLiteral("debugPrint"),
    };
}

LanguageSpec specFor(const QString &language)
{
    LanguageSpec spec;
    spec.name = language;

    if (language == QLatin1String("c") || language == QLatin1String("cpp")) {
        spec.preprocessor = true;
        spec.lineComments = QStringList{QStringLiteral("//")};
        spec.keywords = commonKeywords();
        spec.keywords += setOf(cLikeKeywords());
        spec.types = setOf({
            QStringLiteral("int"), QStringLiteral("char"), QStringLiteral("short"),
            QStringLiteral("long"), QStringLiteral("float"), QStringLiteral("double"),
            QStringLiteral("unsigned"), QStringLiteral("signed"), QStringLiteral("bool"),
            QStringLiteral("size_t"), QStringLiteral("ssize_t"), QStringLiteral("wchar_t"),
            QStringLiteral("void_t"), QStringLiteral("int8_t"), QStringLiteral("int16_t"),
            QStringLiteral("int32_t"), QStringLiteral("int64_t"), QStringLiteral("uint8_t"),
            QStringLiteral("uint16_t"), QStringLiteral("uint32_t"), QStringLiteral("uint64_t"),
            QStringLiteral("QString"), QStringLiteral("QByteArray"), QStringLiteral("QVariant"),
        });
    } else if (language == QLatin1String("dart") || language == QLatin1String("js")
               || language == QLatin1String("ts") || language == QLatin1String("java")
               || language == QLatin1String("kotlin") || language == QLatin1String("go")
               || language == QLatin1String("rust")) {
        spec.lineComments = QStringList{QStringLiteral("//")};
        spec.keywords = commonKeywords();
        spec.keywords += setOf(cLikeKeywords());
        spec.capitalizedTypes = language != QLatin1String("js");
        if (language == QLatin1String("ts")) {
            spec.keywords += setOf({QStringLiteral("type"), QStringLiteral("declare"),
                                    QStringLiteral("readonly"), QStringLiteral("keyof"),
                                    QStringLiteral("namespace")});
        }
        if (language == QLatin1String("rust")) {
            spec.keywords += setOf({QStringLiteral("u8"), QStringLiteral("i32"),
                                    QStringLiteral("u32"), QStringLiteral("usize"),
                                    QStringLiteral("String"), QStringLiteral("Vec")});
        }
    } else if (language == QLatin1String("python")) {
        spec.tripleQuotes = true;
        spec.lineComments = QStringList{QStringLiteral("#")};
        spec.keywords = commonKeywords();
        spec.keywords += setOf({QStringLiteral("elif"), QStringLiteral("None"),
                                QStringLiteral("True"), QStringLiteral("False"),
                                QStringLiteral("as"), QStringLiteral("del"),
                                QStringLiteral("from"), QStringLiteral("not")});
        spec.capitalizedTypes = true;
    } else if (language == QLatin1String("bash")) {
        spec.blockComments = false;
        spec.lineComments = QStringList{QStringLiteral("#")};
        spec.keywords = setOf({QStringLiteral("if"), QStringLiteral("then"),
                               QStringLiteral("else"), QStringLiteral("elif"),
                               QStringLiteral("fi"), QStringLiteral("for"),
                               QStringLiteral("while"), QStringLiteral("do"),
                               QStringLiteral("done"), QStringLiteral("case"),
                               QStringLiteral("esac"), QStringLiteral("in"),
                               QStringLiteral("function"), QStringLiteral("local"),
                               QStringLiteral("export"), QStringLiteral("return"),
                               QStringLiteral("echo"), QStringLiteral("set"),
                               QStringLiteral("cd"), QStringLiteral("source")});
    } else if (language == QLatin1String("yaml") || language == QLatin1String("toml")
               || language == QLatin1String("ini")) {
        spec.blockComments = false;
        spec.keyValue = true;
        spec.lineComments = QStringList{QStringLiteral("#")};
        spec.keywords = setOf({QStringLiteral("true"), QStringLiteral("false"),
                               QStringLiteral("null"), QStringLiteral("yes"),
                               QStringLiteral("no"), QStringLiteral("on"),
                               QStringLiteral("off")});
    } else if (language == QLatin1String("json")) {
        spec.blockComments = false;
        spec.keyValue = true;
        spec.keywords = setOf({QStringLiteral("true"), QStringLiteral("false"),
                               QStringLiteral("null")});
    } else if (language == QLatin1String("css")) {
        spec.lineComments = QStringList{QStringLiteral("//")};
    } else if (language == QLatin1String("sql")) {
        spec.lineComments = QStringList{QStringLiteral("--")};
        spec.keywords = setOf({
            QStringLiteral("select"), QStringLiteral("from"), QStringLiteral("where"),
            QStringLiteral("insert"), QStringLiteral("into"), QStringLiteral("values"),
            QStringLiteral("update"), QStringLiteral("set"), QStringLiteral("delete"),
            QStringLiteral("create"), QStringLiteral("table"), QStringLiteral("alter"),
            QStringLiteral("drop"), QStringLiteral("index"), QStringLiteral("join"),
            QStringLiteral("left"), QStringLiteral("right"), QStringLiteral("inner"),
            QStringLiteral("outer"), QStringLiteral("on"), QStringLiteral("group"),
            QStringLiteral("order"), QStringLiteral("by"), QStringLiteral("having"),
            QStringLiteral("limit"), QStringLiteral("offset"), QStringLiteral("union"),
            QStringLiteral("as"), QStringLiteral("and"), QStringLiteral("or"),
            QStringLiteral("not"), QStringLiteral("null"), QStringLiteral("primary"),
            QStringLiteral("key"), QStringLiteral("foreign"), QStringLiteral("references"),
        });
        spec.types = setOf({QStringLiteral("int"), QStringLiteral("integer"),
                            QStringLiteral("varchar"), QStringLiteral("text"),
                            QStringLiteral("boolean"), QStringLiteral("timestamp"),
                            QStringLiteral("bigint"), QStringLiteral("serial")});
        spec.capitalizedTypes = false;
    } else if (language == QLatin1String("cmake") || language == QLatin1String("make")
               || language == QLatin1String("dockerfile")
               || language == QLatin1String("nginx")) {
        spec.blockComments = false;
        spec.lineComments = QStringList{QStringLiteral("#")};
        if (language == QLatin1String("cmake")) {
            spec.keywords = setOf({QStringLiteral("cmake_minimum_required"),
                                   QStringLiteral("project"), QStringLiteral("set"),
                                   QStringLiteral("find_package"), QStringLiteral("include"),
                                   QStringLiteral("add_executable"), QStringLiteral("add_library"),
                                   QStringLiteral("target_link_libraries"),
                                   QStringLiteral("target_include_directories"),
                                   QStringLiteral("target_compile_definitions"),
                                   QStringLiteral("install"), QStringLiteral("option"),
                                   QStringLiteral("if"), QStringLiteral("else"),
                                   QStringLiteral("elseif"), QStringLiteral("endif"),
                                   QStringLiteral("foreach"), QStringLiteral("endforeach"),
                                   QStringLiteral("function"), QStringLiteral("endfunction")});
        } else if (language == QLatin1String("dockerfile")) {
            spec.keywords = setOf({QStringLiteral("FROM"), QStringLiteral("RUN"),
                                   QStringLiteral("COPY"), QStringLiteral("ADD"),
                                   QStringLiteral("WORKDIR"), QStringLiteral("ENV"),
                                   QStringLiteral("EXPOSE"), QStringLiteral("ENTRYPOINT"),
                                   QStringLiteral("CMD"), QStringLiteral("ARG"),
                                   QStringLiteral("LABEL"), QStringLiteral("USER")});
        }
    } else if (language == QLatin1String("xml")) {
        spec.name = QStringLiteral("xml");
    } else if (language == QLatin1String("markdown")) {
        spec.name = QStringLiteral("markdown");
    } else if (language == QLatin1String("diff")) {
        spec.name = QStringLiteral("diff");
    } else {
        // Unknown language: no highlighting at all.
        spec = LanguageSpec();
        return spec;
    }

    return spec;
}

bool isIdentStart(QChar c)
{
    return c.isLetter() || c == QLatin1Char('_') || c == QLatin1Char('$');
}

bool isIdentPart(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_') || c == QLatin1Char('$');
}

int scanQuoted(const QString &text, int start, QChar quote)
{
    const int n = text.size();
    int i = start + 1;
    while (i < n) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\\')) {
            i += 2;
            continue;
        }
        if (c == quote)
            return i + 1;
        ++i;
    }
    return n;
}

} // namespace

class CodeHighlighter : public QSyntaxHighlighter
{
public:
    enum State {
        Normal = 0,
        InBlockComment = 1,
        InTripleString = 2,
    };

    explicit CodeHighlighter(QTextDocument *document)
        : QSyntaxHighlighter(document)
    {
    }

    void configure(const QString &language, bool dark)
    {
        m_spec = specFor(language);
        m_dark = dark;
        m_blockEnd = QStringLiteral("*/");
        buildFormats();
        rehighlight();
    }

protected:
    void highlightBlock(const QString &text) override
    {
        const int n = text.size();
        setCurrentBlockState(Normal);

        if (m_spec.name.isEmpty()) {
            return; // unknown language: leave plain
        }
        if (m_spec.name == QLatin1String("diff")) {
            highlightDiff(text);
            return;
        }
        if (m_spec.name == QLatin1String("markdown")) {
            highlightMarkdown(text);
            return;
        }
        if (m_spec.name == QLatin1String("xml")) {
            highlightXml(text);
            return;
        }

        int i = 0;
        const int prevState = previousBlockState();
        if (prevState == InBlockComment) {
            const int end = text.indexOf(m_blockEnd);
            if (end < 0) {
                setFormat(0, n, m_commentFormat);
                setCurrentBlockState(InBlockComment);
                return;
            }
            setFormat(0, end + m_blockEnd.size(), m_commentFormat);
            i = end + m_blockEnd.size();
        } else if (prevState == InTripleString) {
            const int end = text.indexOf(m_tripleDelimiter);
            if (end < 0) {
                setFormat(0, n, m_stringFormat);
                setCurrentBlockState(InTripleString);
                return;
            }
            setFormat(0, end + m_tripleDelimiter.size(), m_stringFormat);
            i = end + m_tripleDelimiter.size();
        }

        while (i < n) {
            const QChar c = text.at(i);

            // Block comment.
            if (m_spec.blockComments && text.midRef(i, 2) == QLatin1String("/*")) {
                const int end = text.indexOf(QLatin1String("*/"), i + 2);
                if (end < 0) {
                    setFormat(i, n - i, m_commentFormat);
                    setCurrentBlockState(InBlockComment);
                    return;
                }
                setFormat(i, end + 2 - i, m_commentFormat);
                i = end + 2;
                continue;
            }

            // Line comment.
            bool lineComment = false;
            for (const QString &marker : m_spec.lineComments) {
                if (!marker.isEmpty() && text.midRef(i, marker.size()) == marker) {
                    setFormat(i, n - i, m_commentFormat);
                    lineComment = true;
                    break;
                }
            }
            if (lineComment)
                break;

            // Preprocessor directive (only at the start of a line).
            if (m_spec.preprocessor && c == QLatin1Char('#')
                && text.left(i).trimmed().isEmpty()) {
                setFormat(i, n - i, m_metaFormat);
                break;
            }

            // Python triple-quoted strings.
            if (m_spec.tripleQuotes && (text.midRef(i, 3) == QLatin1String("\"\"\"")
                                        || text.midRef(i, 3) == QLatin1String("'''"))) {
                m_tripleDelimiter = text.mid(i, 3);
                const int end = text.indexOf(m_tripleDelimiter, i + 3);
                if (end < 0) {
                    setFormat(i, n - i, m_stringFormat);
                    setCurrentBlockState(InTripleString);
                    return;
                }
                setFormat(i, end + 3 - i, m_stringFormat);
                i = end + 3;
                continue;
            }

            // Quoted string.
            if (c == QLatin1Char('"') || c == QLatin1Char('\'')
                || (c == QLatin1Char('`')
                    && (m_spec.name == QLatin1String("js")
                        || m_spec.name == QLatin1String("ts")
                        || m_spec.name == QLatin1String("go")))) {
                const int end = scanQuoted(text, i, c);
                setFormat(i, end - i, m_stringFormat);
                i = end;
                continue;
            }

            // Number.
            if (c.isDigit()) {
                int j = i;
                while (j < n
                       && (text.at(j).isLetterOrNumber() || text.at(j) == QLatin1Char('.')
                           || text.at(j) == QLatin1Char('_') || text.at(j) == QLatin1Char('x'))) {
                    ++j;
                }
                setFormat(i, j - i, m_numberFormat);
                i = j;
                continue;
            }

            // Identifier: keyword, type or function name.
            if (isIdentStart(c)) {
                int j = i + 1;
                while (j < n && isIdentPart(text.at(j)))
                    ++j;
                const QString word = text.mid(i, j - i);

                // "key:" / "key =" in YAML/TOML/INI/JSON.
                if (m_spec.keyValue) {
                    int k = j;
                    while (k < n && text.at(k) == QLatin1Char(' '))
                        ++k;
                    const bool isKey = k < n
                        && (text.at(k) == QLatin1Char(':') || text.at(k) == QLatin1Char('='));
                    if (isKey) {
                        setFormat(i, j - i, m_attrFormat);
                        i = j;
                        continue;
                    }
                }

                if (m_spec.keywords.contains(word)) {
                    setFormat(i, j - i, m_keywordFormat);
                } else if (m_spec.types.contains(word)
                           || (m_spec.capitalizedTypes && word.at(0).isUpper())) {
                    setFormat(i, j - i, m_typeFormat);
                } else {
                    int k = j;
                    while (k < n && text.at(k).isSpace())
                        ++k;
                    if (k < n && text.at(k) == QLatin1Char('('))
                        setFormat(i, j - i, m_functionFormat);
                }
                i = j;
                continue;
            }

            ++i;
        }
    }

private:
    void buildFormats()
    {
        const QColor commentColor(0x7f, 0x8c, 0x8d);
        const QColor keywordColor = m_dark ? QColor(0xc6, 0x78, 0xdd) : QColor(0xa6, 0x26, 0xa4);
        const QColor stringColor = m_dark ? QColor(0x98, 0xc3, 0x79) : QColor(0x50, 0xa1, 0x4f);
        const QColor numberColor = m_dark ? QColor(0xd1, 0x9a, 0x66) : QColor(0x98, 0x68, 0x01);
        const QColor functionColor = m_dark ? QColor(0x61, 0xaf, 0xef) : QColor(0x40, 0x78, 0xf2);
        const QColor typeColor = m_dark ? QColor(0xe5, 0xc0, 0x7b) : QColor(0xc1, 0x84, 0x01);
        const QColor tagColor = m_dark ? QColor(0xe0, 0x6c, 0x75) : QColor(0xe4, 0x56, 0x49);

        m_commentFormat = QTextCharFormat();
        m_commentFormat.setForeground(commentColor);
        m_commentFormat.setFontItalic(true);

        m_keywordFormat = QTextCharFormat();
        m_keywordFormat.setForeground(keywordColor);
        m_keywordFormat.setFontWeight(QFont::Bold);

        m_stringFormat = QTextCharFormat();
        m_stringFormat.setForeground(stringColor);

        m_numberFormat = QTextCharFormat();
        m_numberFormat.setForeground(numberColor);

        m_functionFormat = QTextCharFormat();
        m_functionFormat.setForeground(functionColor);

        m_typeFormat = QTextCharFormat();
        m_typeFormat.setForeground(typeColor);

        m_attrFormat = QTextCharFormat();
        m_attrFormat.setForeground(tagColor);

        m_metaFormat = QTextCharFormat();
        m_metaFormat.setForeground(keywordColor);
    }

    // Markdown: headings, fences, inline code and list markers.
    void highlightMarkdown(const QString &text)
    {
        const int n = text.size();
        const QString trimmed = text.trimmed();
        if (trimmed.startsWith(QLatin1String("```")) || trimmed.startsWith(QLatin1String("~~~"))) {
            setFormat(0, n, m_commentFormat);
            return;
        }
        if (trimmed.startsWith(QLatin1Char('#'))) {
            setFormat(0, n, m_keywordFormat);
            return;
        }
        const int quote = trimmed.indexOf(QLatin1Char('>'));
        if (quote == 0)
            setFormat(0, text.indexOf(QLatin1Char('>')) + 1, m_commentFormat);

        for (int i = 0; i < n; ++i) {
            if (text.at(i) == QLatin1Char('`')) {
                const int end = text.indexOf(QLatin1Char('`'), i + 1);
                if (end < 0)
                    break;
                setFormat(i, end + 1 - i, m_stringFormat);
                i = end;
            }
        }
    }

    // Diff: added/removed/hunk lines.
    void highlightDiff(const QString &text)
    {
        const int n = text.size();
        if (text.startsWith(QLatin1String("+++")) || text.startsWith(QLatin1String("---"))
            || text.startsWith(QLatin1String("diff ")) || text.startsWith(QLatin1String("index "))) {
            setFormat(0, n, m_metaFormat);
        } else if (text.startsWith(QLatin1String("@@"))) {
            setFormat(0, n, m_keywordFormat);
        } else if (text.startsWith(QLatin1Char('+'))) {
            setFormat(0, n, m_stringFormat);
        } else if (text.startsWith(QLatin1Char('-'))) {
            setFormat(0, n, m_attrFormat);
        }
    }

    // XML/HTML: comments, tags, attribute names and strings.
    void highlightXml(const QString &text)
    {
        const int n = text.size();
        int i = 0;
        while (i < n) {
            if (text.midRef(i, 4) == QLatin1String("<!--")) {
                const int end = text.indexOf(QLatin1String("-->"), i + 4);
                if (end < 0) {
                    setFormat(i, n - i, m_commentFormat);
                    setCurrentBlockState(InBlockComment);
                    return;
                }
                setFormat(i, end + 3 - i, m_commentFormat);
                i = end + 3;
                continue;
            }
            const QChar c = text.at(i);
            if (c == QLatin1Char('<')) {
                int j = i + 1;
                if (j < n && (text.at(j) == QLatin1Char('/') || text.at(j) == QLatin1Char('!')))
                    ++j;
                const int nameStart = j;
                while (j < n && (isIdentPart(text.at(j)) || text.at(j) == QLatin1Char('-')
                                 || text.at(j) == QLatin1Char(':')))
                    ++j;
                setFormat(i, 1, m_metaFormat);
                if (j > nameStart)
                    setFormat(nameStart, j - nameStart, m_attrFormat);
                i = j;
                continue;
            }
            if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
                const int end = scanQuoted(text, i, c);
                setFormat(i, end - i, m_stringFormat);
                i = end;
                continue;
            }
            if (isIdentStart(c)) {
                int j = i + 1;
                while (j < n && (isIdentPart(text.at(j)) || text.at(j) == QLatin1Char('-')
                                 || text.at(j) == QLatin1Char(':')))
                    ++j;
                int k = j;
                while (k < n && text.at(k).isSpace())
                    ++k;
                if (k < n && text.at(k) == QLatin1Char('='))
                    setFormat(i, j - i, m_numberFormat);
                i = j;
                continue;
            }
            ++i;
        }
    }

    LanguageSpec m_spec;
    bool m_dark = false;
    QString m_blockEnd = QStringLiteral("*/");
    QString m_tripleDelimiter;

    QTextCharFormat m_commentFormat;
    QTextCharFormat m_keywordFormat;
    QTextCharFormat m_stringFormat;
    QTextCharFormat m_numberFormat;
    QTextCharFormat m_functionFormat;
    QTextCharFormat m_typeFormat;
    QTextCharFormat m_attrFormat;
    QTextCharFormat m_metaFormat;
};

SyntaxHighlighter::SyntaxHighlighter(QObject *parent)
    : QObject(parent)
{
}

SyntaxHighlighter::~SyntaxHighlighter()
{
    // m_highlighter is a QPointer: it may already have been deleted together
    // with the QTextDocument that owns it (page/TextArea teardown).
    delete m_highlighter.data();
}

void SyntaxHighlighter::setDocument(QQuickTextDocument *document)
{
    if (m_document == document)
        return;
    m_document = document;
    m_textDocument = document ? document->textDocument() : nullptr;
    reattach();
    emit documentChanged();
}

void SyntaxHighlighter::setPath(const QString &path)
{
    if (m_path == path)
        return;
    m_path = path;
    reattach();
    emit pathChanged();
}

void SyntaxHighlighter::setDark(bool dark)
{
    if (m_dark == dark)
        return;
    m_dark = dark;
    reattach();
    emit darkChanged();
}

void SyntaxHighlighter::reattach()
{
    // Recreate the highlighter whenever the target document changes; the
    // language and palette are applied in one pass afterwards.
    delete m_highlighter.data();
    m_highlighter = nullptr;
    if (!m_textDocument)
        return;
    m_highlighter = new CodeHighlighter(m_textDocument);
    m_highlighter->configure(languageForPath(m_path), m_dark);
}

QString SyntaxHighlighter::languageForPath(const QString &path)
{
    if (path.isEmpty())
        return QString();
    const QFileInfo info(path);
    const QString fileName = info.fileName();
    const QString suffix = info.suffix().toLower();

    if (fileName == QLatin1String("CMakeLists.txt"))
        return QStringLiteral("cmake");
    if (fileName == QLatin1String("Makefile") || fileName == QLatin1String("GNUmakefile"))
        return QStringLiteral("make");
    if (fileName == QLatin1String("Dockerfile"))
        return QStringLiteral("dockerfile");
    if (fileName == QLatin1String("nginx.conf"))
        return QStringLiteral("nginx");

    static const QHash<QString, QString> map = {
        {QStringLiteral("c"), QStringLiteral("c")},
        {QStringLiteral("h"), QStringLiteral("c")},
        {QStringLiteral("cc"), QStringLiteral("cpp")},
        {QStringLiteral("cpp"), QStringLiteral("cpp")},
        {QStringLiteral("cxx"), QStringLiteral("cpp")},
        {QStringLiteral("hpp"), QStringLiteral("cpp")},
        {QStringLiteral("hh"), QStringLiteral("cpp")},
        {QStringLiteral("dart"), QStringLiteral("dart")},
        {QStringLiteral("js"), QStringLiteral("js")},
        {QStringLiteral("mjs"), QStringLiteral("js")},
        {QStringLiteral("jsx"), QStringLiteral("js")},
        {QStringLiteral("ts"), QStringLiteral("ts")},
        {QStringLiteral("tsx"), QStringLiteral("ts")},
        {QStringLiteral("json"), QStringLiteral("json")},
        {QStringLiteral("yml"), QStringLiteral("yaml")},
        {QStringLiteral("yaml"), QStringLiteral("yaml")},
        {QStringLiteral("xml"), QStringLiteral("xml")},
        {QStringLiteral("html"), QStringLiteral("xml")},
        {QStringLiteral("htm"), QStringLiteral("xml")},
        {QStringLiteral("svg"), QStringLiteral("xml")},
        {QStringLiteral("css"), QStringLiteral("css")},
        {QStringLiteral("py"), QStringLiteral("python")},
        {QStringLiteral("go"), QStringLiteral("go")},
        {QStringLiteral("rs"), QStringLiteral("rust")},
        {QStringLiteral("java"), QStringLiteral("java")},
        {QStringLiteral("kt"), QStringLiteral("kotlin")},
        {QStringLiteral("kts"), QStringLiteral("kotlin")},
        {QStringLiteral("sh"), QStringLiteral("bash")},
        {QStringLiteral("bash"), QStringLiteral("bash")},
        {QStringLiteral("zsh"), QStringLiteral("bash")},
        {QStringLiteral("sql"), QStringLiteral("sql")},
        {QStringLiteral("toml"), QStringLiteral("toml")},
        {QStringLiteral("ini"), QStringLiteral("ini")},
        {QStringLiteral("conf"), QStringLiteral("ini")},
        {QStringLiteral("md"), QStringLiteral("markdown")},
        {QStringLiteral("markdown"), QStringLiteral("markdown")},
        {QStringLiteral("cmake"), QStringLiteral("cmake")},
        {QStringLiteral("mk"), QStringLiteral("make")},
        {QStringLiteral("patch"), QStringLiteral("diff")},
        {QStringLiteral("diff"), QStringLiteral("diff")},
    };
    return map.value(suffix);
}
