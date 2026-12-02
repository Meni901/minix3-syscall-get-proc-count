# System Call `get_proc_count()` no MINIX 3

**Disciplina:** Sistemas Operacionais  
**Aluno:** Victor Ramos  
**Ambiente:** MINIX 3.3.0 em máquina virtual

## Objetivo

Implementar uma chamada de sistema que retorna a quantidade de entradas ocupadas na tabela de processos do Process Manager (PM), disponibilizando o resultado a programas em espaço de usuário por meio da libc.

## Situação da entrega

A implementação foi concluída, compilada e testada na máquina virtual. A chamada recebeu o número 48 (`PM_GET_PROC_COUNT`), e `NR_PM_CALLS` foi atualizado para 49.

## Estrutura dos arquivos

Os caminhos abaixo são relativos à pasta interna `minix3-syscall-get-proc-count/` do repositório.

| Arquivo | Finalidade |
|---|---|
| `src/minix/include/minix/callnr.h` | Número da syscall e total de chamadas do PM |
| `src/minix/servers/pm/table.c` | Registro na tabela de chamadas |
| `src/minix/servers/pm/proto.h` | Protótipo da função interna |
| `src/minix/servers/pm/misc.c` | Implementação da contagem |
| `src/minix/servers/pm/main.c` | Mensagem de depuração |
| `src/minix/lib/libc/sys/get_proc_count.c` | Wrapper da libc |
| `src/minix/lib/libc/sys/Makefile.inc` | Inclusão do wrapper na compilação |
| `src/include/unistd.h` | Declaração pública da função |
| `user/test_get_proc_count.c` | Teste pela interface pública |
| `user/teste_direto.c` | Teste direto de IPC |
| `docs/relatorio_tenico.md` | Relatório técnico |

## Funcionamento

O programa chama `get_proc_count()`. O wrapper inicializa uma mensagem e executa `_syscall(PM_PROC_NR, PM_GET_PROC_COUNT, &m)`. O microkernel encaminha a mensagem ao PM, que utiliza `call_vec` para executar `do_get_proc_count()`. A função percorre `mproc` e conta as entradas marcadas com `IN_USE`.

## Compilação e teste

É necessário utilizar uma instalação compatível do MINIX 3.3.0 com os fontes em `/usr/src`. Os arquivos em `src/` correspondem aos caminhos relativos dessa árvore. Após integrar as alterações, é necessário recompilar e instalar a libc e a imagem de inicialização atualizada, incluindo o PM, e reiniciar utilizando essa imagem. Compilar apenas o PM não garante que ele seja carregado no boot.

Com os arquivos de teste copiados para o MINIX, execute:

```sh
cc test_get_proc_count.c -o teste
./teste
cc teste_direto.c -o direto
./direto
```

Resultados observados:

```text
DEBUG: call=48
Processos ativos: 41
```

```text
DEBUG: call=48
IPC: 0
PM: 41
```

O valor 41 corresponde ao estado do sistema durante o teste e pode variar. A contagem inclui entradas ocupadas do PM, não apenas processos em execução na CPU. A mensagem DEBUG foi mantida intencionalmente.

## Dificuldades

A ausência inicial dos fontes, problemas de configuração da VM, erros de compilação e o retorno `Function not implemented` foram obstáculos durante o desenvolvimento. A implementação foi posteriormente validada com sucesso. Consulte o relatório técnico para mais detalhes.
