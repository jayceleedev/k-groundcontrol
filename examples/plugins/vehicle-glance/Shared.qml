pragma Singleton
import QtQml

// One object per plugin engine: the background writes it, the panel reads it.
QtObject {
    property int vfrHudCount: 0
    property int sysStatusCount: 0
    property int savedTotal: 0
    property string savedAt: ""
}
