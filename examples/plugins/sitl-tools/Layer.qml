import QtQml
import Kgc.Addon

// The map layer is data: the app draws these shapes under the vehicles.
MapShapes {
    readonly property var vehicle: Addon.activeVehicle
    readonly property real homeLat: vehicle ? vehicle.position.homeLatDeg : NaN
    readonly property real homeLon: vehicle ? vehicle.position.homeLonDeg : NaN

    shapes: Number.isFinite(homeLat) && Number.isFinite(homeLon)
            ? [{kind: "circle", center: {lat: homeLat, lon: homeLon}, radiusM: 50, color: "accent", fill: "#332563eb", width: 2}]
            : []
}
