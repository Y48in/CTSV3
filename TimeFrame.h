#ifndef TIMEFRAME_H
#define TIMEFRAME_H

#include <QObject>
#include <QMetaEnum>

class TimeFrame : public QObject
{
    Q_OBJECT
public:
    TimeFrame(QObject *parent=nullptr){}
    enum TimeFrameEnum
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
    Q_ENUM(TimeFrameEnum)

    static QByteArray getStringRepresentation(TimeFrameEnum timeFrameEnum)
    {
        // static QMetaEnum metaEnum = QMetaEnum::fromType<TimeFrameEnum>();
        // auto result = metaEnum.valueToKey(timeFrameEnum);
        // if(result == nullptr)
        //     return QByteArray();
        // return result;

        switch (timeFrameEnum) {
        case TimeFrame::Sec1:
            return "1sec";
            break;
        case TimeFrame::Min1:
            return "1min";
            break;
        case TimeFrame::Min3:
            return "3min";
            break;
        case TimeFrame::Min5:
            return "5min";
            break;
        case TimeFrame::Min15:
            return "15min";
            break;
        case TimeFrame::Min30:
            return "30min";
            break;
        case TimeFrame::Hour1:
            return "1hour";
            break;
        case TimeFrame::Hour2:
            return "2hour";
            break;
        case TimeFrame::Hour4:
            return "4hour";
            break;
        case TimeFrame::Hour6:
            return "6hour";
            break;
        case TimeFrame::Hour8:
            return "8hour";
            break;
        case TimeFrame::Hour12:
            return "12hour";
            break;
        case TimeFrame::Day1:
            return "1day";
            break;
        case TimeFrame::Day3:
            return "3day";
            break;
        case TimeFrame::Week1:
            return "1week";
            break;
        case TimeFrame::Month1:
            return "1mon";
            break;
        default:
            return QByteArray();
        }
    }
};
Q_DECLARE_METATYPE(TimeFrame::TimeFrameEnum)

#endif // TIMEFRAME_H
