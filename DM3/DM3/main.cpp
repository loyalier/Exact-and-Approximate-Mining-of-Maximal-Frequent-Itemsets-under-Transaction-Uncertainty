#include "Itemset.h"
#include <iostream>
#include <fstream>
#include <ctime>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <Windows.h>
#include <Psapi.h>
#include <map>
#pragma comment(lib, "psapi.lib")
using namespace std;

//定义并初始化相关参数
char* inputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\mushroom.txt";
char* outputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\mushroom_FreqResult.txt";
int minSup = 0;//需要的两个阈值，最小支持度和最小概率
double minSupDouble = 0;
double minProb = 0;    //概率阈值（用以挖掘基于支持度和概率的频繁项集）
double pft = 0;        //为频繁概率的阈值（对频繁项集进行筛选，得到最大频繁概率阈值）
bool chernoffChecking = true;
vector<vector<int>> CountItems;		//按项集内元素个数分级存项集序号
//bool maxFrequent = true;

//全局变量
vector<vector<int>*> database;		 //按照行去保存所有的项值
vector<vector<int>*> closedata;      //保存挖掘得到的频繁项集
vector<double> databaseProb;         //每一个项集的概率
//vector<double>* expectSup;            //单项集对应的期望支持度
//int minSup;							//最小支持度（Integer类型）
int transactionCount = 0;			 //数据库事务数
int maxItem = 0;					 //最大item，生成数字，代表非确定事务数据库所有项集
int maxItem1 = 0;                    //挖掘出的频繁项集中的最长项集的元素个数
int transactionCount1 = 0;           //进行概率频繁项集挖掘而得到的频繁项集的数目
//int NumItemset = 0;
vector<Itemset> oneItemsets;		 //只有一个item的itemset（未必平凡，也未必是closed）
vector<vector<Itemset>> closedItemsets;	//频繁项集的结果集
vector<Itemset> FPItemsts;           //一维遍历频繁项集(按一项集、二项集、三项集等的顺序排列)
vector<Itemset> MFPItemsets;         //保存最大频繁概率项集
int computeCount = 0;

void getDatabase()   //从给定的数据库文件获取数据集
{
	ifstream infile(inputFilePath);

	infile >> transactionCount >> maxItem;//数据集中事务个数以及最大项集

	database.resize(transactionCount, NULL);   //保存数据库

	databaseProb.resize(transactionCount, 0);  //保存数据库概率
	int n = 0;
	for (int i = 0; i < transactionCount; i++){
		infile >> databaseProb[i];  //存每一行的概率
		infile >> n;//该事务中项集个数;
		vector<int>* v = new vector<int>;  //这个vector是保存每一行的item的
		v->resize(n, 0);//事务项集
		int j = 0;
		for (j; j < n; j++)
			infile >> (*v)[j];
		database[i] = v;
	}
	infile.close();
}

vector<int> retainAll(vector<int> set1, vector<int> set2)//取两个项集的交集 
{
	vector<int>::iterator set1It = set1.begin();
	vector<int> retSet;

	while (set1It != set1.end()){
		vector<int>::iterator set2It = set2.begin();
		while (set2It != set2.end()){
			if ((*set1It) == (*set2It)){
				retSet.push_back(*set1It);
				break;
			}
			++set2It;
		}
		++set1It;
	}
	return retSet;
}

bool isAppear(int transactionIndex, vector<int> items)
{
	int pri1 = 0;
	int pri2 = 0;
	while (pri1 < (int)database[transactionIndex]->size() && pri2 < (int)items.size())
	{
		if ((*database[transactionIndex])[pri1] > items[pri2])
			return false;
		if ((*database[transactionIndex])[pri1] < items[pri2])
			pri1++;
		else
		{
			pri1++;
			pri2++;
		}
	}
	if (pri2 >= (int)items.size())
		return true;
	return false;
}

void prepareOneItemsets()	  //这个函数是计算所有的项在事务数据库中出现的次数		
{
	for (int i = 0; i < maxItem; i++)
	{
		vector<int> v;
		v.push_back(i);
		Itemset is(v);  //用v来初始化is,相当于用v来初始化Itemset类中的items成员变量
		for (int j = 0; j < transactionCount; j++)
		{
			if (isAppear(j, v))
			{
				is.transactionList.push_back(j);
				is.expectSupport += databaseProb[j];//databaseProb表示地址
			}
		}
		oneItemsets.push_back(is);
	}
}

//bool chernoffCheck(Itemset p)//剪枝条件:期望支持度或者上边界小于最小置信度
//{
//	double numE = 2.718281828;
//	double lb = 0, ub = 0;
//	double t1 = log(minProb) / log(numE);
//	lb = p.expectSupport - sqrt(-2 * p.expectSupport * (log(1 - minProb) / log(numE)));
//	ub = (2 * p.expectSupport - t1 + sqrt(t1 * t1 - 8 * p.expectSupport * t1)) / 2;
//	if (ub < minSup)
//		return true;
//	return false;
//}

bool chernoffCheck(Itemset p){
	double numE = 2.718281828;
	double num = (minSup - p.expectSupport - 1) / p.expectSupport;
	if (num >= 2 * numE - 1 && pow(2, (-1) * pow(num, 2) * p.expectSupport) < minProb)
		return false;
	if (num > 0 && num < 2 * numE - 1 && pow(numE, (-1) * pow(num, 2) * p.expectSupport / 4) < minProb)
		return false;//false表示该项集不满足要求
	return true;
}

double getFrequentProb(vector<int> transactionIndexes, bool needPruning) //动规计算项集频繁概率
{
	if ((int)transactionIndexes.size() < minSup)
		return 0;
	vector<vector<double>> dpStack;  //这个vectoor变量的类型是vector
	for (int i = 0; i < 2; i++)
	{
		vector<double> ds;
		ds.resize((int)transactionIndexes.size() - minSup + 1, 1);
		dpStack.push_back(ds);
	}
	int from = 0, to = 1;
	for (int i = 0; i < minSup; i++)
	{
		for (int j = 0; j < (int)transactionIndexes.size() - minSup + 1; j++)
		{
			dpStack[to][j] = dpStack[from][j] * databaseProb[transactionIndexes[i + j]];
			if (j > 0)
				dpStack[to][j] += dpStack[to][j - 1] * (1 - databaseProb[transactionIndexes[i + j]]);
		}
		from = 1 - from;
		to = 1 - to;
		if (needPruning && dpStack[from].back() < minProb)
			return 0;
	}
	return dpStack[from].back();
}

vector<Itemset> getOneCandidateItemsets()		//需先进行prepareOneItemsets，获得一项候选集
{
	vector<Itemset> result;
	//实现一项集的筛选和排序(按照期望支持度升序进行排列)
	for (int i = 0; i < maxItem; i++)
		//for (int i = 0; i < oneItemsets.size(); i++)
	{
		if (oneItemsets[i].getCount() < minSup)  //getCount获得的是transactionList的大小,也就是有几个transaction包含
			continue;
		if (chernoffChecking && !chernoffCheck(oneItemsets[i]))  //过滤非频繁项集
		{
			continue;
		}
		double fp = getFrequentProb(oneItemsets[i].transactionList, true);
		if (fp < minProb)
			continue;
		result.push_back(oneItemsets[i]);
		result.back().frequentProb = fp;
	}
	return result;
}

bool insert_cmp(Itemset current){
	//判断待插入项集是否被包含在现有结果集中
	//true表示现有结果集中不含待插入项集，false表示现有结果集已经包含待插入数组
	int n1, n2, n3;
	n1 = (int)closedItemsets.size();//结果集包含的项集个数
	//if (n1 == 0)        //现有结果集为空，则直接插入待插入项集
	//return true;     
	int num = current.getItemsSize();//待插入项集的元素个数
	vector<int> b = current.getItems();
	int i1 = num;//索引，ct1表示待插入项集中已经被包含的元素个数
	//父集只可能是结果集中项集数量大于待插入项集数量的部分
	//结果数据集中第一维是代表项集元素个数，遍历时只需要考虑大于等于待插入项集元素个数的部分即可
	for (i1; i1 < n1; i1++){
		int i2 = 0;
		for (i2; i2 < closedItemsets[i1].size(); i2++){
			int i3 = 0, j1 = 0, ct1 = 0;
			while (i3 < closedItemsets[i1][i2].getItemsSize() && j1 < num){
				//退出循环的条件是此层结果项集遍历完毕或者待插入项集遍历完毕
				vector<int> a = closedItemsets[i1][i2].getItems();
				if (a[i3] == b[j1]){
					ct1++;
					i3++, j1++;
				}
				else if (a[i3] < b[j1])
					i3++;
				else
					j1++;
			}
			//if (j1 < num)  //如果此时待插入项集遍历完毕，项集数量大于待插入项集的数量的结果集
			//return true;              //也可能存在其父集;
			if (i3 <= closedItemsets[i1][i2].getItemsSize() && ct1 == num)
				//if (j1 == ct1)
				//假设存在父集，返回false；继续找，遍历完还不存在，则返回true；
				//ct等于num表示待插入项集被包含于某一项集数量大于它的项集中，返回false
				return false;
		}
	}
	return true;
}

void insertResult(Itemset is, int itemCount)
{
	//输出当前符合要求的频繁项集，判断程序进程
	/***********************************************/
	/***********************************************/
	cout << "{ ";
	for (auto e : is.items)
	{
		cout << e << " ";
	}
	cout << "}" << endl;
	/***********************************************/
	/***********************************************/
	while ((int)closedItemsets.size() < itemCount)
	{
		vector<Itemset> v;
		closedItemsets.push_back(v);
	}
	/*if (insert_cmp(is))
		closedItemsets[itemCount - 1].push_back(is);*/
	closedItemsets[itemCount - 1].push_back(is);
}

void ItemsetGrowth(vector<Itemset> &candidateItemsets, int itemCount)
{
	for (int i = 0; i < (int)candidateItemsets.size(); i++)//遍历候选项集
	{
		//扩展
		bool needCompute = true;//是否需要计算，初始值设为true
		int pri = 0;
		bool panding = false;
		for (int j = 0; j < candidateItemsets[i].items.back(); j++)//遍历当前项集之前的数字
		{
			if (pri < (int)candidateItemsets[i].items.size() - 1 && j == candidateItemsets[i].items[pri])
				//pri表示此时的候选项集中的元素
			{
				pri++;
				continue;
			}
			if ((int)oneItemsets[j].transactionList.size() < (int)candidateItemsets[i].transactionList.size())
				continue;
			int pri1 = 0, pri2 = 0;
			//
			while (pri1 < (int)candidateItemsets[i].transactionList.size() && pri2 < (int)oneItemsets[j].transactionList.size())
			{
				if (candidateItemsets[i].transactionList[pri1] < oneItemsets[j].transactionList[pri2])
					break;
				if (candidateItemsets[i].transactionList[pri1] > oneItemsets[j].transactionList[pri2])
					pri2++;
				else
				{
					pri1++;
					pri2++;
				}
			}
			if (pri1 >= (int)candidateItemsets[i].transactionList.size())
			{
				needCompute = false;
				panding = true;
				break;
			}
		}


		//右扩展
		vector<Itemset> newCandidate;
		for (int j = candidateItemsets[i].items.back() + 1; j < maxItem; j++)//当前项集之后的元素
			//以递增的数字表示非确定事务数据库中的项集，此步模拟深搜的思想，不断添加当前候选项集之后的元素，
			//并进行支持度的判断，
		{
			Itemset nc(candidateItemsets[i].items);
			nc.items.push_back(j);
			int pri1 = 0, pri2 = 0;//候选项集和单项集中进行遍历判断
			bool panding = true;
			while (pri1 < (int)candidateItemsets[i].transactionList.size() && pri2 < (int)oneItemsets[j].transactionList.size())
			{
				//比较刚加入的单项集和原项集组成的新的项集在非确定数据库中同时出现的位置
				if (candidateItemsets[i].transactionList[pri1] < oneItemsets[j].transactionList[pri2])
				{
					panding = false;
					pri1++;
				}
				else if (candidateItemsets[i].transactionList[pri1] > oneItemsets[j].transactionList[pri2])
					pri2++;
				else
				{
					nc.transactionList.push_back(candidateItemsets[i].transactionList[pri1]);
					pri1++;
					pri2++;
				}
			}
			if (nc.getCount() < minSup)
				continue;
			if (chernoffChecking && !chernoffCheck(nc))
			{
				continue;
			}

			//频繁概率的计算以及判断
			double fp2 = getFrequentProb(nc.transactionList, true);
			if (fp2 < minProb)
				continue;
			else
			{
				nc.frequentProb = fp2;
			}

			newCandidate.push_back(nc);
			
		}
		//递归
		ItemsetGrowth(newCandidate, itemCount + 1);
		insertResult(candidateItemsets[i], itemCount);
	}
}
//
void mine_PFItemset()
{
	prepareOneItemsets();  //准备所有的一项集
	vector<Itemset> oneCandidate = getOneCandidateItemsets();
	ItemsetGrowth(oneCandidate, 1);
}

void reOrder_0(vector<vector<Itemset>> &c){//对挖掘得到的频繁项集进行重新排序
	//每个单项集之后的是其深度优先遍历得到的所有父集
	int k = 0,i1, i2, i3;
	int n1 = c.size(), n2, n3;
	vector<int> temp1;
	//vector<int> temp2;
	while (k < c[0].size()){
		//temp2 = c[0][k].getItems();
		FPItemsts.push_back(c[0][k]);//单项集元素存入频繁项集集合中
		for (i1 = 1; i1 < n1; i1++){
			n2 = c[i1].size();
			for (i2 = 0; i2 < n2; i2++){
				if (c[0][k].getFirstItem() == c[i1][i2].getFirstItem())
				FPItemsts.push_back(c[i1][i2]);
			}
		}
		k++;
	}
}

void reOrder(vector<vector<Itemset>> &c){//对挖掘得到的频繁项集进行遍历
	//结果项集顺序不发生改变，只是将二维vector变为一维，
	//同时将频繁项集的结果集进行一维遍历保存，和closedata一一对应
	int n1 = c.size();
	int n2 = 0;
	//int i2;
	for (int i1 = 0; i1 < n1; i1++){
		n2 = c[i1].size();
		//循环开始之前将索引置为0
		for (int i2 = 0; i2 < n2; i2++){
			vector<int>* v = new vector<int>;
			*v = c[i1][i2].getItems();
			closedata.push_back(v);
			FPItemsts.push_back(c[i1][i2]);
		}
	}
}

void getclosedfig()//需先进行prepareOneItemsets，得到闭关系图，存入了next。
{
	//for (int j = 1; j < maxItem1; j++)
	for (int j = 1; j <= maxItem1; j++)
	{
		vector<int> v;
		for (int i = 0; i < transactionCount1; i++)
		{
			if ((*closedata[i]).size() == j)//如果是j项集push进v
			{
				v.push_back(i);
			}
		}
		CountItems.push_back(v);//存储所有j项集的序号
	}
	//for (int i = 1; i <= maxItem1; i++)
	for (int i = 1; i <= maxItem1 - 1; i++)
		//构建项集关系图，应该基于排完序之后的结果集，和CountItems中记录的序号一一对应；
		//同时也应该有next和flaglist集合记录对应关系图中对应关系
	{
		for (int j = 0; j < CountItems[i].size(); j++)
		{
			for (int p = i - 1; p >= 0; p--)
			{
				for (int q = 0; q < CountItems[p].size(); q++)
				{
					int up = CountItems[i][j];//上层的项的序号
					int down = CountItems[p][q];//下层的项的序号
					if (*closedata[down] == retainAll(*closedata[up], *closedata[down]))//下层是否被上层包含
					{
						//判断能否将down的next链接为up
						bool ifhas = false;//初始化为false，表示up的flagList中为保存当前down节点
						for (int k = 0; k < FPItemsts[up].flagList.size(); k++)
						{
							if (down == FPItemsts[up].flagList[k])//已存在，则将ifhas标志位置为true；
								ifhas = true;
						}
						if (!ifhas)//up的flagList不存在down，此时进行是否包含关系的判断，对应数据结构也要修改
						{
							//如果down的next链接为up，给up的flaglist里加入down
							FPItemsts[down].next.push_back(up);
							FPItemsts[up].flagList.push_back(down);
							//给up的flaglist里面继续添加down的flaglist内容，并且去掉重复的不加进去
							for (int k = 0; k < FPItemsts[down].flagList.size(); k++)
							{
								bool push = true;
								for (int l = 0; l < FPItemsts[up].flagList.size(); l++)
								{
									if (FPItemsts[down].flagList[k] == FPItemsts[up].flagList[l])
									{
										push = false;
										break;
									}
								}
								if (push)
								{
									FPItemsts[up].flagList.push_back(FPItemsts[down].flagList[k]);
								}
							}

						}
					}
				}
			}
		}
	}
}

double getClosedfigProb(Itemset is)//根据我们存的闭关系图计算概率
{
	double sum = 0.0;
	vector<int> v;
	v = is.next;
	int tier = 1;
	//v是is的下一层
	while (v.size() != 0)//v不停地找下一层，找到顶层，没有next为止
	{
		for (int i = 0; i < v.size(); i++)//在is的next序列中进行查找并进行判断
		{
			//double pp = getDnf(is, oneItemsets[v[i]].items);
			double fp1 = FPItemsts[v[i]].frequentProb;
			if (tier % 2 == 1)//若是奇数层，则加上其频繁概率；
				sum += fp1;
			else              //若是偶数层，则减去其频繁概率；
				sum -= fp1;
		}
		//遍历v找出v的下一层的序号存在v0里，并且重复的序号不存
		//v中的每个节点的下一层存放在v0中
		vector<int> v0;
		for (int i = 0; i < v.size(); i++)
		{
			for (int j = 0; j < FPItemsts[v[i]].next.size();j++)
			{
				bool send = true;//初始化标志位，为真则将其加入v0中
				for (int k = 0; k < v0.size(); k++)//检查v的下一层序号，若是有重复的则不存
					//此时的检查范围是v0，遍历v0，看确定是否有已经出现的序号
				{
					if (FPItemsts[v[i]].next[j] == v0[k])
					{
						send = false;
						break;              //已经找到了重复，则直接退出本层循环
					}
				}
				if (send)
					v0.push_back(FPItemsts[v[i]].next[j]);
			}
		}
		//将v的下一层重新给v
		v.clear();
		v = v0;
		tier++;
	}
	//容斥原理计算时概率可能为负，频繁概率相减可能超过1
	/***********************************************/
	if (sum < 0)
		return 0;
	else
		return is.frequentProb - sum;
	/***********************************************/
	//return is.frequentProb - sum;
}

void select_MPFItemset(){
	for (int i_m = 0; i_m < FPItemsts.size(); i_m++){ //i_m表示索引
		//遍历FPItemsts进行最大频繁概率的计算
		FPItemsts[i_m].MaxFProb = getClosedfigProb(FPItemsts[i_m]);
		//const double EPSINON = 0.00000001;//判断double类型数据是否相等，设置精度差
		//double temp1 = FPItemsts[i_m].MaxFProb - pft;//记录当前最大频繁概率和阈值的比较
		//if (abs(temp1) <= EPSINON)
		//	MFPItemsets.push_back(FPItemsts[i_m]);
		if (FPItemsts[i_m].MaxFProb >= pft)
			MFPItemsets.push_back(FPItemsts[i_m]);
	}
}

void mine_MPFItemset(){
	reOrder(closedItemsets);
	maxItem1 = closedItemsets.back().back().getItemsSize(), transactionCount1 = closedata.size();
	getclosedfig();
	select_MPFItemset();
}

int main(int argc, char* argv[])
{
	inputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\mushroom.txt";
	outputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\mushroom_FreqResult_0.2_0.1.txt";
	minSupDouble = 0.2;//支持度设置为事务数目的
	minProb = 0.1;  //频繁阈值
	pft = 0.05;      //最大概率阈值
	chernoffChecking = 1;
	getDatabase();  //这里是处理数据库数据

	minSup = minSupDouble * transactionCount;
	//minSup = 1;

	long lastTime = time(0);

	mine_PFItemset();//挖掘频繁项集

	mine_MPFItemset();//基于频繁项集进行最大概率频繁项集的挖掘

	lastTime = (long)time(0) - lastTime;
	int Fp_resultCount = 0, maxFp_resultCount = 0;//前者为频繁项集数量，后者为最大概率频繁项集数量
	for (int i = 0; i < (int)closedItemsets.size(); i++)
		Fp_resultCount += closedItemsets[i].size();
	maxFp_resultCount = MFPItemsets.size();
	//resultCount = FPItemsts.size();
	//transactionCount1 = FPItemsts.size();

	ofstream outfile(outputFilePath);
	//频繁项集结果
	cout << "频繁项集结果数量: " << Fp_resultCount;
	outfile << "频繁项集结果数量: " << Fp_resultCount;
	if (Fp_resultCount > 0)
	{
		cout << "(";
		outfile << " (";
		for (int i = 0; i < (int)closedItemsets.size() - 1; i++)
		{
			cout << (int)closedItemsets[i].size() << ", ";
			outfile << (int)closedItemsets[i].size() << ", ";
		}
		cout << (int)closedItemsets.back().size() << ")" << endl;
		outfile << (int)closedItemsets.back().size() << ")" << endl;
	}
	//最大概率频繁项集结果
	cout << "最大频繁项集结果数量: " << maxFp_resultCount << endl;
	outfile << "最大频繁项集结果数量: " << maxFp_resultCount << endl;
	/*cout << "其中需计算的结果数量: " << computeCount << endl;
	outfile << "其中需计算的结果数量: " << computeCount << endl;*/
	cout << "支持度阈值：" << minSup << " 概率阈值：" << minProb << " 最大频繁概率阈值：" << pft << endl;
	outfile << "支持度阈值：" << minSup << " 概率阈值：" << minProb<<" 最大频繁概率阈值：" << pft << endl;
	cout << "运行时间: " << lastTime << "s" << endl;
	outfile << "运行时间: " << lastTime << "s" << endl;
	HANDLE handle = GetCurrentProcess();
	PROCESS_MEMORY_COUNTERS pmc;
	GetProcessMemoryInfo(handle, &pmc, sizeof(pmc));
	cout << "最大占用内存: " << setprecision(2) << fixed << pmc.WorkingSetSize / 1024.0 / 1024.0 << "MB" << endl;
	outfile << "最大占用内存: " << setprecision(2) << fixed << pmc.WorkingSetSize / 1024.0 / 1024.0 << "MB" << endl;
	cout << endl;
	outfile << endl << "结果: " << endl;
	if (maxFp_resultCount > 0)
	{
		/*cout << "(";
		outfile << " (";*/
		for (int i = 0; i < (int)MFPItemsets.size(); i++)
		{
			cout << MFPItemsets[i] << " " << endl;
			outfile << MFPItemsets[i] << " " << endl;
		}
		/*cout << ")" << endl;
		outfile << ")" << endl;*/
	}
	/*for (int i = 0; i < (int)closedItemsets.size(); i++)
	{
		for (int j = 0; j < (int)closedItemsets[i].size(); j++)
			outfile << closedItemsets[i][j] << endl;
	}*/
	/*for (int i = 0; i < (int)MFPItemsets.size(); i++){
		outfile << MFPItemsets[i]<< endl;
	}*/
	/*for (int i = 0; i < (int)closedItemsets.size(); i++)
	{
		outfile << FPItemsts[i]<< endl;
	}*/
	outfile.close();

	system("pause");
	return 0;
}
