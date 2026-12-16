// Consultas TCTL para o modelo formal do CPS Joint Node (Secao V-C, Eqs. 5-8)
// Executar com: verifyta.exe -s cps_joint_node.xml cps_joint_node.q

// Eq. (5): Ausencia de deadlock
A[] not deadlock

// Eq. (6): Limite de reacao para SAFE-STOP apos perda de ambos os canais (z <= T_hb + T_c)
A[] (Obs.waiting imply z <= T_HB + T_C)

// Eq. (7): Perda de apenas um canal, sem falha de sensor/UV, nunca leva a SAFE-STOP
A[] not (Node.SafeStop and oneChannelOnly())

// Eq. (8) literal do artigo: perda do canal A em ACTIVE sempre leva a DEGRADED
(Node.Active and ChA.down) --> Node.Degraded

// Eq. (8) alternativa resistente a falha quase simultanea de ChB:
(Node.Active and ChA.down) --> (Node.Degraded or Node.SafeStop)

// Verificacoes de alcancabilidade (sanidade do modelo)
E<> Node.Active
E<> Node.Degraded
E<> Node.SafeStop
