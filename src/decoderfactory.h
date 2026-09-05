#ifndef DECODERFACTORY_H
#define DECODERFACTORY_H

#include <QObject>
#include <QVector>


#include "decoder.h"


class DecoderFactory : public QObject
{
    Q_OBJECT
private:
    explicit DecoderFactory(QObject *parent = nullptr);


public:
    typedef Decoder *(*CreateDecoderFunc)();

    struct DecoderInfo
    {
        CreateDecoderFunc func;
        QString name;
    } ;


    Decoder *createDecoder(QString name);

    void registerDecoder(QString name, CreateDecoderFunc createFunc);
    QStringList getDecoderNames();

    static DecoderFactory *getFactory();

private:
    QVector<DecoderInfo> m_decoders;

};



#endif // DECODERFACTORY_H
