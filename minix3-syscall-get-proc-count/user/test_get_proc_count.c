#include <stdio.h>
#include <unistd.h>

int main(void)
{
	int count = get_proc_count();

	if (count == -1)
	{

		perror("get_proc_count");
		return 1;
	}

	printf("Processos ativos: %d\n", count);

	return 0;

}
