#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include<omp.h>
#include<string.h>
#include<vector>
#include <fstream>
#include <string>
using namespace std;
/*
most important commands
MPI_Init(&argc, &argv);
MPI_Comm_size(MPI_COMM_WORLD, &world_size);
MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
MPI_Finalize();
Send and Recieve

fflush(stdout);
#pragma omp for reduction(*:ans)
snprintf(mess, sizeof(mess), "Our Factorial of %d is : %d", fac, ans);
*/
/*
Rules to deal with 
Our ranks in order to do
Rank 0 : This is our master .
We will send from master to all processes using point to point
each process has its own data 
Rank 1 : Calculating factorial process 
.....
Rank 2 : Reversing string process
.....
Rank 3 : Spliting files into 2 files even and odd line process
.....
Rank 4 : Matrix 50x50 addition
.....
each process will send back its own data to master !


*/
void Task1SendandRec()
{
	/*
		Specifiy each data to each process
		 Our protocol : Try to send the length of your content ,
		 then send you content safely
		 1-
		 Sending : To calculate factorial , just send the number you want to calculate
		 Recieving : message of the result.
	*/
	char ans[20000];
	int factorial;
	printf("Enter the number of factorial \n");
	fflush(stdout);
	scanf_s("%d", &factorial);
	MPI_Send(&factorial, 1, MPI_INT, 1, 5, MPI_COMM_WORLD);
	MPI_Recv(ans, 20000, MPI_CHAR, 1, 5, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	printf("%s", ans);
	fflush(stdout);
}
void Task1RecandSend()
{
	char mess[20000];
	int ans = 1, fac = 1;
	/*
	  1-Recieving : the number factorial data ,
	  do a good process .
	  we will do parallel reduction (cyclic distribution)
	  Sending : make a meaningful message of the result.
	*/
	MPI_Recv(&fac, 1, MPI_INT, 0, 5, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
#pragma omp parallel num_threads(5)
	{
#pragma omp for reduction(*:ans)
		for (int i = 1; i <= fac; i++)
			ans *= i;
	}
	snprintf(mess, sizeof(mess), "Our Factorial of %d is : %d\n", fac, ans);
	MPI_Send(mess, strlen(mess) + 1, MPI_CHAR, 0, 5, MPI_COMM_WORLD);
}

void Task2SendandRec()
{
	/*
		Specifiy each data to each process
		 Our protocol : Try to send the length of your content ,
		 then send you content safely
		 2-
		 Sending : To calculate reverse , just apply the protocol above
		 Recieving : message of the result.
	*/
	char ans[20000];
	char strx[20000];
	printf("Enter the original string :  \n");
	fflush(stdout);
	scanf_s("%s", strx, (unsigned)sizeof(strx));
	int len = strlen(strx)+1;
	MPI_Send(&len, 1, MPI_INT, 2, 6, MPI_COMM_WORLD);
	MPI_Send(strx, strlen(strx)+1, MPI_CHAR, 2, 7, MPI_COMM_WORLD);
	MPI_Recv(ans, 20000, MPI_CHAR, 2, 8, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	printf("%s", ans);
	fflush(stdout);
}
void Task2RecandSend()
{
	/*
	  1-Recieving : the original string,
	  do a good process .
	  we will do simple for and with formula i and n-i-1 we will just swap
	  do for parallel in order to increase performance
	  DON'T FORGET \0 as a count !. 
	  Sending : make a meaningful message of the result.
	*/
	int len;
	MPI_Recv(&len,1,MPI_INT,0,6,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
	// create array of VARIABLE length
	char* p = (char*)malloc(len);
	MPI_Recv(p, len,MPI_CHAR,0,7, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	#pragma omp parallel num_threads(5)
	{
		#pragma omp for
		for (int i = 0; i < (len-1) / 2; i++)
		{
			char temp = p[i];
			p[i] = p[len - 2 - i];
			p[len - 2 - i] = temp;
		}
	}
	char mess[20000];
	snprintf(mess, sizeof(mess), "The reversed string is %s \n", p);
	MPI_Send(mess, strlen(mess) + 1,MPI_CHAR, 0, 8, MPI_COMM_WORLD);
	free(p);
}

void Task3SendandRec()
{
	/*
		Specifiy each data to each process
		 Our protocol : Try to send the length of your content ,
		 then send you content safely
		 3-
		 Sending : First,we need to create pointer of in , even and odd files.
		 After that we send the pointer with mpi to process3
		 Recieving  : message of the result.
	*/
	char inputFile[] = "C:\\Users\\KTS\\source\\repos\\ParallelMPITesting\\Debug\\try.txt";
	ifstream in(inputFile);
	vector<string>data;
	string line;
	while (getline(in,line))
		data.push_back(line);
	
	in.close();

	//first send the length of lines !!
	int len = data.size();
	MPI_Send(&len,1,MPI_INT,3,8,MPI_COMM_WORLD);
	//Then, calculate the total characters in file !!
	int total_size = 0;
	for (auto& it : data)
		total_size += it.size()+1;
	MPI_Send(&total_size, 1, MPI_INT, 3, 9, MPI_COMM_WORLD);

	//Afterthat , we will convert 2d array of char to 1d array of char

	std::vector<char> buffer(total_size);

	int offset = 0;
	for (auto& s : data)
	{
		memcpy(buffer.data() + offset, s.c_str(), s.size() + 1);
		offset += s.size() + 1;
	}
	MPI_Send(buffer.data(), total_size, MPI_CHAR, 3, 10, MPI_COMM_WORLD);
	char mess[20000];
	MPI_Recv(mess, 20000, MPI_CHAR, 3, 11, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	printf("%s", mess);
	fflush(stdout);
}
void Task3RecandSend()
{
	/*
	  1-Recieving : the content of file,
	  do a good process .
	  we will do simple for and with formula i and n-i-1 we will just swap
	  do for parallel in order to increase performance
	  DON'T FORGET \0 as a count !.
	  Sending : make a meaningful message of the result.
	*/

	//first recieve the length of lines!!
	int n;
	MPI_Recv(&n, 1, MPI_INT, 0, 8, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//Second , recieve the number of chars in whole file
	int total_size;
	MPI_Recv(&total_size, 1, MPI_INT, 0, 9, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//After that ,Intialize the buffer and get all content in 1d array char
	std::vector<char> buffer(total_size);
	MPI_Recv(buffer.data(), total_size, MPI_CHAR, 0, 10, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//convert 1d array to 2d array
	vector<string> vec;
	vec.reserve(n);

	int offset = 0;

	for (int i = 0; i < n; i++)
	{
		std::string s(buffer.data() + offset);
		vec.push_back(s);
		offset += s.size() + 1;
	}
	//now we have our whole file in vec vector!!
	 char evenFile[] = "C:\\Users\\KTS\\source\\repos\\ParallelMPITesting\\Debug\\even.txt"
		, oddFile[] = "C:\\Users\\KTS\\source\\repos\\ParallelMPITesting\\Debug\\odd.txt";
	 FILE* even = nullptr;
	 FILE* odd = nullptr;

	 fopen_s(&even, evenFile, "w");
	 fopen_s(&odd, oddFile, "w");
	#pragma omp parallel sections
	{
		#pragma omp section
		{
			for (int i = 1; i < n; i+=2)
			{
					vec[i] += '\n';
					fputs(vec[i].c_str(), even);
			}
		}
		#pragma omp section
		{
			for (int i = 0; i < n; i+=2)
			{
				vec[i] += '\n';
				fputs(vec[i].c_str(), odd);
			}
		}
	}
	char mess[20000];
	snprintf(mess, sizeof(mess), "The file has been splited sucessfully in is %s \n %s \n", evenFile,oddFile);
	MPI_Send(mess, strlen(mess) + 1, MPI_CHAR, 0, 11, MPI_COMM_WORLD);
	
}

void Task4SendandRec()
{
	// first initalize our mat
	int mat[50][50];
	int size = 50 * 50;
	// fill matrices (example)
	for (int i = 0; i < 50; i++)
		for (int j = 0; j < 50; j++)
		{
			mat[i][j] = i + j;
		}
	for (int i = 0; i < 50; i++)
	{
		for (int j = 0; j < 50; j++)
		{
			printf("%d ", mat[i][j]);
		}
		printf("\n");
	}
	/*After Initializing, we would send from Node master 0
	 to Prenode process4
	 BEFORE Sending , we should convert our array 2d to 1d !!
	*/
	std::vector<int> mat1d(size);

	int k = 0;
	for (int i = 0; i < 50; i++)
		for (int j = 0; j < 50; j++)
		{
			mat1d[k] = mat[i][j];
			k++;
		}
	// send it from node 0 to Prenode !
	MPI_Send(&size, 1, MPI_INT, 4, 1211, MPI_COMM_WORLD);
	MPI_Send(mat1d.data(), size, MPI_INT, 4, 1212, MPI_COMM_WORLD);
	//recieve each result from Prenode ! (not done yet)
	char ansn5[20000];
	MPI_Recv(ansn5, 20000, MPI_CHAR, 4, 121, MPI_COMM_WORLD,MPI_STATUS_IGNORE);
	char ansn6[20000];
	MPI_Recv(ansn6, 20000, MPI_CHAR, 4, 122, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	char ansn7[20000];
	MPI_Recv(ansn7, 20000, MPI_CHAR, 4, 123, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	char ansn8[20000];
	MPI_Recv(ansn8, 20000, MPI_CHAR, 4, 124, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	char ansn9[20000];
	MPI_Recv(ansn9, 20000, MPI_CHAR, 4, 125, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	printf("%s\n%s\n%s\n%s\n%s",ansn5, ansn6, ansn7, ansn8, ansn9);
}
void PreNode()
{
	//Start recieving all data in proper order !
	int size = 0;
	MPI_Recv(&size, 1, MPI_INT, 0, 1211, MPI_COMM_WORLD,MPI_STATUS_IGNORE);
	vector<int>mat1d(size);
	MPI_Recv(mat1d.data(), size, MPI_INT, 0, 1212, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	//Recreate the matrix 2 
	/*
	Specifiy each data to each process
	 Our protocol : Try to send the length of your content ,
	 then send you content safely
	 4-
	 Sending : First,we need to rank which process will be working.
	 (aka : addition , subtraction,..,so on)
	 (12)addition done
	 (13)subtraction done
	 (14)reverse done
	 (15)dot product
	 (16)transpose
	 each one has its own process with its send and recv!
	 Recieving  : each process has its own message of the result.
*/
	// start matrix 2 with 2d 
	int mat2[50][50];
	for (int i = 0; i < 50; i++)
		for (int j = 0; j < 50; j++)
		{
			mat2[i][j] = i - j;
		}
	//then convert 2d matrix into 1d
	int k = 0;
	vector<int>mat22d(size);
	for (int i = 0; i < 50; i++)
		for (int j = 0; j < 50; j++)
		{
			mat22d[k] = mat2[i][j];
			k++;
		}
	printf("Our main would do these types of matrix operation \n");
	printf("1-Addition\n2-Subtraction\n3-Reverse\n4-Dot Product\n5-Transpose\n");
	printf("Assuming our 2 default matrices are : \nA : \n");
	for (int i = 0; i < size; i++)
	{
		if ((i + 1) % 50 == 0)
			printf("%d\n", mat1d[i]);
		else
			printf("%d ", mat1d[i]);
	}
	printf("B : \n");
	for (int i = 0; i < size; i++)
	{
		if ((i + 1) % 50 == 0)
			printf("%d\n", mat22d[i]);
		else
			printf("%d ", mat22d[i]);
	}
	/*After Initializing, we would send from preNode
 to nodes : 5,6,7,8,9 with its own tags
*/

	//node pre and 5 ;
	char ansn5[20000];
	MPI_Send(&size, 1, MPI_INT, 5, 131, MPI_COMM_WORLD);
	MPI_Send(mat1d.data(), size, MPI_INT, 5, 132, MPI_COMM_WORLD);
	MPI_Send(mat22d.data(), size, MPI_INT, 5, 133, MPI_COMM_WORLD);
	MPI_Recv(ansn5, 20000, MPI_CHAR, 5, 134, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//node pre and 6
	char ansn6[20000];
	MPI_Send(&size, 1, MPI_INT, 6, 141, MPI_COMM_WORLD);
	MPI_Send(mat1d.data(), size, MPI_INT, 6, 142, MPI_COMM_WORLD);
	MPI_Recv(ansn6, 20000, MPI_CHAR, 6, 143, MPI_COMM_WORLD, MPI_STATUS_IGNORE);


	//node pre and 7
	char ansn7[20000];
	MPI_Send(&size, 1, MPI_INT, 7, 151, MPI_COMM_WORLD);
	MPI_Send(mat1d.data(), size, MPI_INT, 7, 152, MPI_COMM_WORLD);
	MPI_Send(mat22d.data(), size, MPI_INT, 7, 153, MPI_COMM_WORLD);
	MPI_Recv(ansn7, 20000, MPI_CHAR, 7, 154, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//node pre and 8
	char ansn8[20000];
	MPI_Send(&size, 1, MPI_INT, 8, 161, MPI_COMM_WORLD);
	MPI_Send(mat1d.data(), size, MPI_INT, 8, 162, MPI_COMM_WORLD);
	MPI_Send(mat22d.data(), size, MPI_INT, 8, 163, MPI_COMM_WORLD);
	MPI_Recv(ansn8, 20000, MPI_CHAR, 8, 164, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//node pre and 9
	char ansn9[20000];
	MPI_Send(&size, 1, MPI_INT, 9, 171, MPI_COMM_WORLD);
	MPI_Send(mat1d.data(), size, MPI_INT, 9, 172, MPI_COMM_WORLD);
	MPI_Recv(ansn9, 20000, MPI_CHAR, 9, 173, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//Sending back to master
	// start addition
	MPI_Send(ansn5, strlen(ansn5) + 1,MPI_CHAR,0,121,MPI_COMM_WORLD);
	MPI_Send(ansn6, strlen(ansn6) + 1, MPI_CHAR, 0, 122, MPI_COMM_WORLD);
	MPI_Send(ansn7, strlen(ansn7) + 1, MPI_CHAR, 0, 123, MPI_COMM_WORLD);
	MPI_Send(ansn8, strlen(ansn8) + 1, MPI_CHAR, 0, 124, MPI_COMM_WORLD);
	MPI_Send(ansn9, strlen(ansn9) + 1, MPI_CHAR, 0, 125, MPI_COMM_WORLD);

	
}
void Task4withNode5()
{
	//Start with recieving all data in proper order
	int size = 0;
	MPI_Recv(&size,1,MPI_INT,4,131,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
	vector<int>mat1(size), mat2(size),res(size);
	MPI_Recv(mat1.data(), size, MPI_INT, 4, 132, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	MPI_Recv(mat2.data(), size, MPI_INT, 4, 133, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//Now , we have the data in 1d array , and this is addition
	// just do openmp with reduction for

#pragma omp parallel for
	for (int i = 0; i < size; i++)
	{
		res[i] = mat1[i] + mat2[i];
	}
	char mess[20000];
	snprintf(mess, sizeof(mess), "Our final Addition matrix is : \n");
	int offset = strlen(mess);
	for (int i = 0; i < 2500; i++)
	{
		if ((i + 1) % 50 == 0)
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"\n");
		}
		else
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
		}
	}
	//After preparing the final answer just get back to prenode
	MPI_Send(mess, strlen(mess)+1, MPI_CHAR, 4, 134, MPI_COMM_WORLD);
}
void Task4withNode6()
{
	//Start with recieving all data in proper order
	int size = 0;
	MPI_Recv(&size, 1, MPI_INT, 4, 141, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	vector<int>mat1(size), res(size);
	MPI_Recv(mat1.data(), size, MPI_INT, 4, 142, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//Now , we have the data in 1d array , and this is Reversed
	// just do openmp with reduction for

#pragma omp parallel for
	for (int i = 0; i < size; i++)
		res[i] = mat1[size - 1 - i];

	char mess[20000];
	snprintf(mess, sizeof(mess), "Our final Reversed matrix is : \n");
	int offset = strlen(mess);
	for (int i = 0; i < 2500; i++)
	{
		if ((i + 1) % 50 == 0)
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"\n");
		}
		else
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
		}
	}
	//After preparing the final answer just get back to node pre
	MPI_Send(mess, strlen(mess) + 1, MPI_CHAR, 4, 143, MPI_COMM_WORLD);
}
void Task4withNode7()
{
	//Start with recieving all data in proper order
	int size = 0;
	MPI_Recv(&size, 1, MPI_INT, 4, 151, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	vector<int>mat1(size), mat2(size), res(size);
	MPI_Recv(mat1.data(), size, MPI_INT, 4, 152, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	MPI_Recv(mat2.data(), size, MPI_INT, 4, 153, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	//Now , we have the data in 1d array , and this is addition
	// just do openmp with reduction for

#pragma omp parallel for
	for (int i = 0; i < size; i++)
	{
		res[i] = mat1[i] - mat2[i];
	}
	char mess[20000];
	snprintf(mess, sizeof(mess), "Our final Subtraction matrix is : \n");
	int offset = strlen(mess);
	for (int i = 0; i < 2500; i++)
	{
		if ((i + 1) % 50 == 0)
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"\n");
		}
		else
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
		}
	}
	//After preparing the final answer just get back to pre node
	MPI_Send(mess, strlen(mess) + 1, MPI_CHAR, 4, 154, MPI_COMM_WORLD);
}
void Task4withNode8()
{
	//Start with recieving all data in proper order
	int size = 0;
	MPI_Recv(&size, 1, MPI_INT, 4, 161, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	vector<int>mat1(size), mat2(size), res(size);
	MPI_Recv(mat1.data(), size, MPI_INT, 4, 162, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	MPI_Recv(mat2.data(), size, MPI_INT, 4, 163, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

#pragma omp parallel for
	for (int i = 0; i < size; i++)
	{
		res[i] = mat1[i] * mat2[i];
	}
	char mess[20000];
	snprintf(mess, sizeof(mess), "Our final Dot matrix is : \n");
	int offset = strlen(mess);
	for (int i = 0; i < 2500; i++)
	{
		if ((i + 1) % 50 == 0)
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"\n");
		}
		else
		{
			offset += snprintf(mess + offset,
				sizeof(mess) - offset,
				"%d ",
				res[i]);
		}
	}
	//After preparing the final answer just get back to prenode
	MPI_Send(mess, strlen(mess) + 1, MPI_CHAR, 4, 164, MPI_COMM_WORLD);
}
void Task4withNode9()
{
	//Start with recieving all data in proper order
	int size = 0;
	MPI_Recv(&size, 1, MPI_INT, 4, 171, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
	vector<int>mat1(size), res(size);
	MPI_Recv(mat1.data(), size, MPI_INT, 4, 172, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

	#pragma omp parallel for
		for (int i = 0; i < 50; i++) {
			for (int j = 0; j < 50; j++) {
				res[j * 50 + i] = mat1[i * 50 + j];
			}
		}

		char mess[20000];
		snprintf(mess, sizeof(mess), "Our final Transpose matrix is : \n");
		int offset = strlen(mess);
		for (int i = 0; i < 2500; i++)
		{
			if ((i + 1) % 50 == 0)
			{
				offset += snprintf(mess + offset,
					sizeof(mess) - offset,
					"%d ",
					res[i]);
				offset += snprintf(mess + offset,
					sizeof(mess) - offset,
					"\n");
			}
			else
			{
				offset += snprintf(mess + offset,
					sizeof(mess) - offset,
					"%d ",
					res[i]);
			}
		}
		//After preparing the final answer just get back to prenode
		MPI_Send(mess, strlen(mess) + 1, MPI_CHAR, 4, 173, MPI_COMM_WORLD);
}
int main(int argc, char** argv)
{
	int si, rank;
	MPI_Init(&argc, &argv);
	MPI_Comm_size(MPI_COMM_WORLD,&si);
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	int factorial;
	// control-flow : Identifying the process master or slaves
	if (!rank)
	{
		Task1SendandRec();
		Task2SendandRec();
		Task3SendandRec();
		Task4SendandRec();
	}
	else if (rank == 1)
		Task1RecandSend();

	else if (rank == 2)
		Task2RecandSend();
	else if (rank == 3)
		Task3RecandSend();
	else if (rank == 4)
		PreNode();
	else if (rank == 5)
		Task4withNode5();
	else if (rank == 6)
		Task4withNode6();
	else if (rank == 7)
		Task4withNode7();
	else if (rank == 8)
		Task4withNode8();
	else if (rank == 9)
		Task4withNode9();
	
	MPI_Barrier(MPI_COMM_WORLD);
	MPI_Finalize();
}
