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
        static QMetaEnum metaEnum = QMetaEnum::fromType<TimeFrameEnum>();
        auto result = metaEnum.valueToKey(timeFrameEnum);
        if(result == nullptr)
            return QByteArray();
        return result;
    }
};
Q_DECLARE_METATYPE(TimeFrame::TimeFrameEnum)

#endif // TIMEFRAME_H
