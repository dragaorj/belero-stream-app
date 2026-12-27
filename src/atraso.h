#pragma once
// O atraso da live, que muda com ela no ar (atraso.cpp).
struct obs_output;
bool DelayHook(struct obs_output *o, int secs); // antes de conectar; false: este OBS não deixa, e vale o atraso dele, que só muda parado
void DelayFree(const struct obs_output *o);
void DelayAgain(const struct obs_output *o); // a conexão caiu: a fila recomeça
bool DelayHas(const struct obs_output *o);
void DelayTo(int secs);
int DelayLeft(); // quantos segundos faltam para o atraso novo valer; -1: nada mudando
bool DelayEnd(const struct obs_output *o); // true: ainda está mandando o que faltava
bool DelayStill(const struct obs_output *o); // encerrando, com a fila ainda saindo
bool DelayDone(const struct obs_output *o);
