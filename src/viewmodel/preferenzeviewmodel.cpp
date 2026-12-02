#include "viewmodel/preferenzeviewmodel.h"

#include "viewmodel/preferenze.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace bilancio {

namespace {

const QString chiaveTema = QStringLiteral("aspetto/tema");

int temaValido(int tema)
{
    return tema >= PreferenzeViewModel::ComeIlDispositivo && tema <= PreferenzeViewModel::Scuro
        ? tema : PreferenzeViewModel::ComeIlDispositivo;
}

} // namespace

PreferenzeViewModel::PreferenzeViewModel(QObject *parent)
    : QObject(parent)
{
    m_tema = temaValido(preferenze::apri().value(chiaveTema, ComeIlDispositivo).toInt());
    applica(m_tema);
}

void PreferenzeViewModel::setTema(int tema)
{
    tema = temaValido(tema);
    if (tema == m_tema)
        return;
    m_tema = tema;
    preferenze::apri().setValue(chiaveTema, m_tema);
    applica(m_tema);
    emit temaCambiato();
}

void PreferenzeViewModel::applicaTemporaneamente(int tema)
{
    applica(temaValido(tema));
}

void PreferenzeViewModel::applica(int tema)
{
    // Unknown = torna a seguire il tema del sistema.
    QGuiApplication::styleHints()->setColorScheme(tema == Chiaro ? Qt::ColorScheme::Light
                                                : tema == Scuro ? Qt::ColorScheme::Dark
                                                                : Qt::ColorScheme::Unknown);
}

} // namespace bilancio
