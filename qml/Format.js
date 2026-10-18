.pragma library

function date(s) {
    if (!s)
        return "";
    var d = new Date(s);
    if (isNaN(d.getTime()))
        return s;
    return Qt.formatDate(d, "yyyy-MM-dd");
}

function urlToPath(u) {
    var s = String(u);
    if (s.indexOf("file://") === 0)
        s = s.substring(7);
    return decodeURIComponent(s);
}
