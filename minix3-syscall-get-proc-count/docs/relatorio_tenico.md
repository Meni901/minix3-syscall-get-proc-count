# Relatório Técnico — Implementação da System Call `get_proc_count()` no MINIX 3

**Autor:** Victor Ramos  
**Disciplina:** Sistemas Operacionais  
**Sistema:** MINIX 3.3.0  
**Ambiente:** Windows e Oracle VirtualBox

## 1. Resumo

O trabalho consistiu na implementação de uma chamada de sistema para consultar a quantidade de processos registrados como em uso no Process Manager (PM). Após dificuldades iniciais na preparação do ambiente, a implementação foi concluída e validada por dois programas em C, um utilizando a interface pública da libc e outro realizando comunicação IPC diretamente com o PM. Ambos retornaram 41 no teste final.

## 2. Dificuldades iniciais

Na primeira tentativa, a máquina virtual não possuía o diretório `/usr/src`, impedindo a alteração e compilação dos fontes. As tentativas de obtenção pela rede com `git` e `pkgin` não funcionaram naquele momento. Também houve falha ao montar a ISO em `/mnt/iso`, com a mensagem `Invalid argument`; o log do VirtualBox indicava unidade óptica vazia. Essas dificuldades foram registradas na versão inicial do relatório. Posteriormente, foi possível trabalhar com a árvore de fontes em `/usr/src` e prosseguir com a implementação.

## 3. Arquitetura e implementação

O MINIX utiliza uma arquitetura microkernel, na qual serviços como o gerenciamento de processos são executados por servidores em espaço de usuário. A nova chamada foi implementada no PM, sem necessidade de criar uma nova chamada interna do microkernel.

### 3.1. Registro da chamada

Em `minix/include/minix/callnr.h`, foi adicionado:

```c
#define PM_GET_PROC_COUNT (PM_BASE + 48)
#define NR_PM_CALLS 49
```

Como `PM_BASE` é zero, o número da chamada é 48. Em `minix/servers/pm/table.c`, foi registrada a associação:

```c
CALL(PM_GET_PROC_COUNT) = do_get_proc_count
```

Em `minix/servers/pm/proto.h`, foi incluído o protótipo `int do_get_proc_count(void);`.

![Figura 1 — Definição de PM_GET_PROC_COUNT e atualização de NR_PM_CALLS.](imagens/registro_syscall.png)

*Figura 1 — Definição de PM_GET_PROC_COUNT e atualização de NR_PM_CALLS.*

![Figura 2 — Registro da nova chamada na tabela call_vec do PM.](imagens/tabela_pm.png)

*Figura 2 — Registro da nova chamada na tabela call_vec do PM.*

### 3.2. Contagem de processos

A função foi implementada em `minix/servers/pm/misc.c`:

```c
int do_get_proc_count(void)
{
    int i;
    int count = 0;

    for (i = 0; i < NR_PROCS; i++) {
        if (mproc[i].mp_flags & IN_USE) {
            count++;
        }
    }
    return count;
}
```

A tabela `mproc` contém os registros de processos mantidos pelo PM. A flag `IN_USE` indica que uma entrada está ocupada. O algoritmo percorre toda a tabela, com complexidade temporal O(NR_PROCS) e espaço adicional constante. O resultado não representa exclusivamente processos executando na CPU: inclui entradas ocupadas, independentemente do estado de escalonamento.

![Figura 3 — Implementação de do_get_proc_count em misc.c.](imagens/contagem_processos.png)

*Figura 3 — Implementação de do_get_proc_count em misc.c.*

### 3.3. Interface da libc

Foi criado `minix/lib/libc/sys/get_proc_count.c`, com a função:

```c
int get_proc_count(void)
{
    message m;
    memset(&m, 0, sizeof(m));
    return (_syscall(PM_PROC_NR, PM_GET_PROC_COUNT, &m));
}
```

O arquivo foi incluído em `minix/lib/libc/sys/Makefile.inc`, e a declaração `int get_proc_count(void);` foi adicionada a `include/unistd.h`.

![Figura 4 — Implementação do wrapper get_proc_count na libc.](imagens/wrapper_libc.png)

*Figura 4 — Implementação do wrapper get_proc_count na libc.*

### 3.4. Fluxo da chamada

1. O programa em espaço de usuário chama `get_proc_count()`.
2. A libc inicializa a mensagem IPC e solicita a chamada 48 ao PM.
3. O microkernel realiza a comunicação entre o programa e o servidor.
4. O PM identifica a chamada por `call_vec` e executa `do_get_proc_count()`.
5. A contagem é devolvida ao programa por meio da mensagem de resposta.

## 4. Compilação e depuração

Durante a compilação, ocorreram erros relacionados à declaração de `struct mproc` em `proto.h`. A declaração antecipada da estrutura e a correção do comentário inicial permitiram compilar e vincular o PM com sucesso.

Mesmo após compilar o programa de teste, inicialmente foi recebido o erro `Function not implemented`. A investigação incluiu a verificação dos cabeçalhos instalados, da tabela `call_vec`, do símbolo `do_get_proc_count` no executável do PM e da imagem de inicialização em `/boot/minix_latest`.

Foi realizada uma compilação limpa do PM com `make clean` e `make`, além de procedimentos de atualização da imagem de inicialização e reinicialização. Em `main.c`, foi mantida uma mensagem de depuração para identificar a chamada 48. O teste direto com `ipc_sendrec` permitiu distinguir o sucesso do transporte IPC do código devolvido pelo PM: inicialmente o transporte retornava zero e o PM retornava -78 (ENOSYS). Após os ajustes, o PM passou a devolver a contagem corretamente. A sequência exata que resolveu o erro de inicialização não está integralmente registrada neste relatório; portanto, não se atribui a falha a uma causa única comprovada.

![Figura 5 — Compilação e vinculação do Process Manager sem erros visíveis.](imagens/compilacao_pm.png)

*Figura 5 — Compilação e vinculação do Process Manager sem erros visíveis.*

![Figura 6 — Diagnóstico inicial: transporte IPC bem-sucedido e resposta -78 do PM.](imagens/diagnostico_ipc.png)

*Figura 6 — Diagnóstico inicial: transporte IPC bem-sucedido e resposta -78 do PM.*

## 5. Testes e resultados

O programa `user/test_get_proc_count.c` utiliza a interface pública, verifica o retorno -1 e exibe a quantidade obtida. O programa `user/teste_direto.c` envia diretamente uma mensagem de tipo 48 ao PM.

| Teste | Resultado observado |
|---|---|
| Interface pública da libc | `Processos ativos: 41` |
| Comunicação IPC direta | `IPC: 0`, `PM: 41` |
| Depuração no PM | `DEBUG: call=48` |

Os dois testes apresentaram o mesmo valor, demonstrando que a chamada foi recebida e que a resposta chegou ao espaço de usuário pelas duas interfaces. O número pode variar conforme os processos existentes. Não foi registrada uma comparação independente com outra ferramenta de contagem nem um teste sistemático de criação e encerramento de processos.

![Figura 7 — Execução final dos dois programas, ambos retornando 41 processos.](imagens/teste_final.png)

*Figura 7 — Execução final dos dois programas, ambos retornando 41 processos.*

## 6. Versionamento

Os arquivos foram transferidos da máquina virtual para o Windows e publicados no GitHub em três commits: implementação no PM (`8f4d8df`), integração com a libc (`2f45ab4`) e programas de teste (`92a6d98`).

![Figura 8 — Histórico local com os três commits de implementação.](imagens/commits.png)

*Figura 8 — Histórico local com os três commits de implementação.*

![Figura 9 — Publicação no GitHub e confirmação de sincronização com origin/main.](imagens/publicacao_github.png)

*Figura 9 — Publicação no GitHub e confirmação de sincronização com origin/main.*

## 7. Conclusão

A implementação da chamada `get_proc_count()` foi concluída e testada no MINIX 3.3.0. O trabalho demonstrou a integração entre programas em espaço de usuário, libc, comunicação IPC e o Process Manager, além da importância de recompilar e inicializar o sistema com os componentes atualizados. Os testes finais confirmaram o funcionamento da chamada no ambiente utilizado.
