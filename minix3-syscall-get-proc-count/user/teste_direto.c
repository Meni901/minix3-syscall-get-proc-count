#include <stdio.h>
#include <lib.h>
#include <string.h>

int main(void)
{
	message m;
	int status;

	memset(&m, 0, sizeof(m));
	m.m_type = 48;

	status = ipc_sendrec(PM_PROC_NR, &m);

	printf("IPC: %d\n", status);
	printf("PM: %d\n", m.m_type);


	

	return 0;

}
