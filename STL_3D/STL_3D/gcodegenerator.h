#ifndef GCODEGENERATOR_H
#define GCODEGENERATOR_H

#include <QString>
#include <QTextStream>
#include <QFile>
#include "b9layout/b9layout.h"

class GCodeGenerator
{
public:
    GCodeGenerator();
    void setLayerHeight(double lh) { layerHeight = lh; }
    void setPrintSpeed(double  mmPerMin) { printSpeed = mmPerMin; }
    void setTravelSpeed(double mmPerMin) { travelSpeed = mmPerMin; }
    void setFilamentDiameter(double d)   { filamentDiam = d; }
    void setNozzleWidth(double w)        { nozzleWidth = w; }

    void addLayer(const QList<PrintLayerPart> &layer);
    bool saveGCode(const QString &filePath);

private:
    double layerHeight;      // mm
    double printSpeed;       // mm/min
    double travelSpeed;      // mm/min
    double filamentDiam;     // mm
    double nozzleWidth;      // mm
    double currentZ;         // mm
    double totalE;           // mm

    QStringList gcode;

    double extrudeLength(double lineLength);
};
#endif
