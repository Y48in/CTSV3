#ifndef TIMEFRAME_H
#define TIMEFRAME_H

#include <QObject>
#include <QMetaEnum>

class Timeframe : public QObject
{
    Q_OBJECT
public:
    Timeframe(QObject *parent=nullptr){}
    enum TimeframeEnum
    {
        Sec1,
        Min1,
        Min3,
        Min5,
        Min15,
        Min30,
        Hour1,
        Hour2,
        Hour4,
        Hour6,
        Hour8,
        Hour12,
        Day1,
        Day3,
        Week1,
        Month1
    };
    Q_ENUM(TimeframeEnum)

    static qint64 getCandleIntervalMS(TimeframeEnum timeframe)
    {
        switch (timeframe) {
        case Timeframe::Sec1: return 1000*1;
        case Timeframe::Min1: return 1000*60*1;
        case Timeframe::Min3: return 1000*60*3;
        case Timeframe::Min5: return 1000*60*5;
        case Timeframe::Min15: return 1000*60*15;
        case Timeframe::Min30: return 1000*60*30;
        case Timeframe::Hour1: return 1000*60*60*1;
        case Timeframe::Hour2: return 1000*60*60*2;
        case Timeframe::Hour4: return 1000*60*60*4;
        case Timeframe::Hour6: return 1000*60*60*6;
        case Timeframe::Hour8: return 1000*60*60*8;
        case Timeframe::Hour12: return 1000*60*60*12;
        case Timeframe::Day1: return 1000*60*60*24*1;
        case Timeframe::Day3: return 1000*60*60*24*3;
        case Timeframe::Week1: return 1000*60*60*24*7*1;
        case Timeframe::Month1: return qint64(1)*1000*60*60*24*30*1;
        default: return 0;
        }
    }

    static QByteArray getStringRepresentation(TimeframeEnum timeframeEnum)
    {
        // static QMetaEnum metaEnum = QMetaEnum::fromType<TimeframeEnum>();
        // auto result = metaEnum.valueToKey(timeframeEnum);
        // if(result == nullptr)
        //     return QByteArray();
        // return result;

        switch (timeframeEnum) {
        case Timeframe::Sec1:
            return "1sec";
            break;
        case Timeframe::Min1:
            return "1min";
            break;
        case Timeframe::Min3:
            return "3min";
            break;
        case Timeframe::Min5:
            return "5min";
            break;
        case Timeframe::Min15:
            return "15min";
            break;
        case Timeframe::Min30:
            return "30min";
            break;
        case Timeframe::Hour1:
            return "1hour";
            break;
        case Timeframe::Hour2:
            return "2hour";
            break;
        case Timeframe::Hour4:
            return "4hour";
            break;
        case Timeframe::Hour6:
            return "6hour";
            break;
        case Timeframe::Hour8:
            return "8hour";
            break;
        case Timeframe::Hour12:
            return "12hour";
            break;
        case Timeframe::Day1:
            return "1day";
            break;
        case Timeframe::Day3:
            return "3day";
            break;
        case Timeframe::Week1:
            return "1week";
            break;
        case Timeframe::Month1:
            return "1Mon";
            break;
        default:
            return QByteArray();
        }
    }
};
// Q_DECLARE_METATYPE(Timeframe::TimeframeEnum)

#endif // TIMEFRAME_H
