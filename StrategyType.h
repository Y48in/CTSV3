#ifndef STRATEGYTYPE_H
#define STRATEGYTYPE_H

#include <QObject>

class StrategyType : public QObject
{
    Q_OBJECT
public:
    enum StrategyTypeEnum {
        Wave,
        Channel
    };
    Q_ENUM(StrategyTypeEnum)
};
Q_DECLARE_METATYPE(StrategyType::StrategyTypeEnum)

#endif // STRATEGYTYPE_H
