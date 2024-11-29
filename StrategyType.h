#ifndef STRATEGYTYPE_H
#define STRATEGYTYPE_H

#include <QObject>
#include <QQmlEngine>

class StrategyType : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_ELEMENT
public:
    enum StrategyTypeEnum {
        Wave,
        Channel,
        SupportResistLevelV2,
        FVG
    };
    Q_ENUM(StrategyTypeEnum)

    Q_INVOKABLE QVariantList getComboBoxModel() const
    {
        static auto metaEnum = QMetaEnum::fromType<StrategyTypeEnum>();
        QVariantList result;
        for(int i{0}; i < metaEnum.keyCount(); ++i)
        {
            QVariantMap contents;
            contents["text"] = metaEnum.key(i);
            contents["value"] = metaEnum.value(i);
            result.append(contents);
        }
        return result;
    }
};
Q_DECLARE_METATYPE(StrategyType::StrategyTypeEnum)

#endif // STRATEGYTYPE_H
