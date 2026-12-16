pragma Singleton
import QtQuick

QtObject {
    // --- Fonts ---
    readonly property string fontSerif: "Lora"
    readonly property string fontSans: "Inter"

    // --- 4.1 Backgrounds, Borders & Text (Warm Paper) ---
    readonly property color bgPaper:          "#FAF8F5"
    readonly property color bgSidebar:        "#F3EFE9"
    readonly property color bgSurface:        "#FFFFFF"
    readonly property color bgSubtle:            "#F6F2EC"
    readonly property color bgSubtleTransparent: "#00F6F2EC"
    readonly property color bgPaperTransparent:  "#00FAF8F5"
    readonly property color borderTransparent:   "#00E8E1D7"
    readonly property color bgCalendarActive: "#FAF4EE"
    readonly property color bgOverlay:        "#472D2926" // rgba(45, 41, 38, 0.28)

    readonly property color borderSubtle:     "#E8E1D7"
    readonly property color borderCard:       "#ECE6DC"
    readonly property color borderHover:      "#D8CFC2"
    readonly property color borderStrong:     "#DCD4C9"
    readonly property color borderDivider:    "#F0EAE1"

    readonly property color textPrimary:      "#2D2926"
    readonly property color textBodyEditor:   "#3E3934"
    readonly property color textBody:         "#5E5850"
    readonly property color textSecondary:    "#766E65"
    readonly property color textMuted:        "#A39A90"
    readonly property color textDisabled:     "#BDB5AB"

    // --- 4.2 Accents, Statuses & 5 Moods ---
    readonly property color accentWarm:       "#C67B52"
    readonly property color accentWarmHover:  "#B56D46"
    readonly property color accentWarmSoft:   "#F5E7DD"

    readonly property color statusSuccessBg:   "#EDF5EF"
    readonly property color statusSuccessText: "#467054"

    readonly property color dangerSoft:       "#C46A60"
    readonly property color dangerBg:         "#FCEEEB"
    readonly property color dangerText:       "#B3564D"

    readonly property color moodGreat:        "#7BA889"
    readonly property color moodGreatSoft:    "#EDF5EF"
    readonly property color moodGreatText:    "#467054"

    readonly property color moodCalm:         "#84A4B5"
    readonly property color moodCalmSoft:     "#EDF3F6"
    readonly property color moodCalmText:     "#547282"

    readonly property color moodNeutral:      "#C4B8A8"
    readonly property color moodNeutralSoft:  "#F3EFEA"
    readonly property color moodNeutralText:  "#6E655B"

    readonly property color moodTired:        "#B8997E"
    readonly property color moodTiredSoft:    "#F5EFE8"
    readonly property color moodTiredText:    "#7A604B"

    readonly property color moodAnxious:      "#C98982"
    readonly property color moodAnxiousSoft:  "#FCEEEB"
    readonly property color moodAnxiousText:  "#9E5750"

    // --- Shadow colors ---
    readonly property color shadowLow:        "#0D2E261F" // 0.05
    readonly property color shadowFloating:   "#102E261F" // 0.06
    readonly property color shadowModal:      "#2429211A" // 0.14

    // --- Layout ---
    readonly property int sidebarWidth:       260
    readonly property int editorMaxWidth:     720
    readonly property int animDuration:       200

    function moodSoftColor(moodName, fallbackColor) {
        if (moodName === "Отлично")    return moodGreatSoft
        if (moodName === "Спокойно")   return moodCalmSoft
        if (moodName === "Нейтрально") return moodNeutralSoft
        if (moodName === "Усталость")  return moodTiredSoft
        if (moodName === "Тревожно")   return moodAnxiousSoft
        return bgSubtle
    }

    function moodTextColor(moodName, fallbackColor) {
        if (moodName === "Отлично")    return moodGreatText
        if (moodName === "Спокойно")   return moodCalmText
        if (moodName === "Нейтрально") return moodNeutralText
        if (moodName === "Усталость")  return moodTiredText
        if (moodName === "Тревожно")   return moodAnxiousText
        return textSecondary
    }

    function moodDotColor(moodName, fallbackColor) {
        if (moodName === "Отлично")    return moodGreat
        if (moodName === "Спокойно")   return moodCalm
        if (moodName === "Нейтрально") return moodNeutral
        if (moodName === "Усталость")  return moodTired
        if (moodName === "Тревожно")   return moodAnxious
        return fallbackColor && fallbackColor !== "" ? fallbackColor : accentWarm
    }

    function formatShortcut(seq) {
        if (!seq || seq === "") return ""
        return seq.replace(/\+/g, " + ")
    }

    // Returns [EN sequence, RU layout equivalent] so Qt QML Shortcut works on both layouts
    function shortcutSequences(seq) {
        if (!seq || seq === "") return []
        var enToRu = {
            "Q":"Й","W":"Ц","E":"У","R":"К","T":"Е","Y":"Н","U":"Г","I":"Ш","O":"Щ","P":"З",
            "A":"Ф","S":"Ы","D":"В","F":"А","G":"П","H":"Р","J":"О","K":"Л","L":"Д",
            "Z":"Я","X":"Ч","C":"С","V":"М","B":"И","N":"Т","M":"Ь"
        }
        var parts = seq.split("+")
        var last = parts[parts.length - 1].toUpperCase()
        if (enToRu[last]) {
            var ruParts = parts.slice(0, parts.length - 1)
            ruParts.push(enToRu[last])
            return [seq, ruParts.join("+")]
        }
        return [seq]
    }

    function daysWord(n) {
        var mod100 = Math.abs(n) % 100
        var mod10 = mod100 % 10
        if (mod100 >= 11 && mod100 <= 19) return "дней"
        if (mod10 === 1) return "день"
        if (mod10 >= 2 && mod10 <= 4) return "дня"
        return "дней"
    }

    function entriesWord(n) {
        var mod100 = Math.abs(n) % 100
        var mod10 = mod100 % 10
        if (mod100 >= 11 && mod100 <= 19) return "записей"
        if (mod10 === 1) return "запись"
        if (mod10 >= 2 && mod10 <= 4) return "записи"
        return "записей"
    }

    function wordsWord(n) {
        var mod100 = Math.abs(n) % 100
        var mod10 = mod100 % 10
        if (mod100 >= 11 && mod100 <= 19) return "слов"
        if (mod10 === 1) return "слово"
        if (mod10 >= 2 && mod10 <= 4) return "слова"
        return "слов"
    }
}
