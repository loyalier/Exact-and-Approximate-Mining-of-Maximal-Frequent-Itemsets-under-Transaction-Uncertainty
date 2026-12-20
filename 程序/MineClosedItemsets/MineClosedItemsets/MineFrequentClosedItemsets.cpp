#include "Itemset.h"
#include <iostream>
#include <fstream>
#include <ctime>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <Windows.h>
#include <Psapi.h>
#pragma comment(lib, "psapi.lib")
using namespace std;

//输入参数吧
char* inputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\u_c20d10k_10000.txt";
char* outputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\u_c20d10k_10000_closedResult.txt";
double minSupDouble = 0.3;
double closedLimit = 0.0;
double minProb = 0.3;
double delta = 0.1;
double epsilon = 0.1;
bool exactResult = false;
bool chernoffChecking = true;
bool leftPruning = true;
bool rightPruning = true;
bool poundPruning = true;

//全局变量
vector<vector<int>*> database;		//保存数据库
vector<vector<int>*> closedata;      //保存挖掘得到的频繁项集
vector<double> databaseProb;		//保存数据库概率
int minSup;							//最小支持度（Integer类型）
int transactionCount = 0;			//数据库交易数
int maxItem = 0;					//最大item
int maxItem1 = 0;                    //挖掘出的频繁项集中的最长项集的元素个数
int transactionCount1 = 0;           //进行概率频繁项集挖掘而得到的频繁项集的数目
double pft = 0.05;                      //为频繁概率的阈值（对频繁项集进行筛选，得到最大频繁概率阈值）
vector<Itemset> oneItemsets;		//只有一个item的itemset（未必平凡，也未必是closed）
vector<vector<Itemset>> closedItemsets;	//最终结果集
vector<vector<int>> CountItems;		//按项集内元素个数分级存项集序号
vector<Itemset> FPItemsts;           //一维遍历频繁项集(按一项集、二项集、三项集等的顺序排列)
vector<Itemset> MFPItemsets;         //保存最大频繁概率项集
vector<Itemset> MFPItemsets_t;       //最大频繁概率项集临时vector
int computeCount = 0;

void getDatabase()
{
	ifstream infile(inputFilePath);
	infile >> transactionCount >> maxItem;
	database.resize(transactionCount, NULL);
	databaseProb.resize(transactionCount, 0);
	int n = 0;
	for (int i = 0; i < transactionCount; i++)
	{
		infile >> databaseProb[i];
		infile >> n;
		vector<int>* v = new vector<int>;
		v->resize(n, 0);
		for (int j = 0; j < n; j++)
			infile >> (*v)[j];
		database[i] = v;
	}
	infile.close();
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

bool chernoffCheck(Itemset p)
{
	double numE = 2.718281828;
	double num = (minSup - p.expectSupport - 1) / p.expectSupport;
	if (num >= 2 * numE - 1 && pow(2, (-1) * num * p.expectSupport) < minProb)
		return false;
	if (num > 0 && num < 2 * numE - 1 && pow(numE, (-1) * pow(num, 2) * p.expectSupport / 4) < minProb)
		return false;
	return true;
}

double getFrequentProb(vector<int> transactionIndexes, bool needPruning)
{
	if ((int)transactionIndexes.size() < minSup)
		return 0;
	vector<vector<double>> dpStack;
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

void prepareOneItemsets()			//取得所有一项集的基础信息
{
	for (int i = 0; i < maxItem; i++)
	{
		vector<int> v;
		v.push_back(i);
		Itemset is(v);
		for (int j = 0; j < transactionCount; j++)
		{
			if (isAppear(j, v)) //判断项集在哪个Tid
			{
				is.transactionList.push_back(j);
				is.expectSupport += databaseProb[j];
			}
		}
		oneItemsets.push_back(is);
	}
}

vector<Itemset> getOneCandidateItemsets()		//需先进行prepareOneItemsets
{
	vector<Itemset> result;
	for (int i = 0; i < maxItem; i++)
	{
		if (oneItemsets[i].getCount() < minSup)
			continue;
		if (chernoffChecking && !chernoffCheck(oneItemsets[i]))
			continue;
		double pp = getFrequentProb(oneItemsets[i].transactionList, true);
		if (pp < minProb)
			continue;
		result.push_back(oneItemsets[i]);
		result.back().frequentProb = pp;
	}
	return result;
}

double getDnf(Itemset is, vector<int> targetItems)
{
	double result = 1;
	vector<int> indexes;
	for (int i = 0; i < (int)is.transactionList.size(); i++)
	{
		if (isAppear(is.transactionList[i], targetItems))
			indexes.push_back(is.transactionList[i]);
		else
			result *= 1 - databaseProb[is.transactionList[i]];
	}
	return result * getFrequentProb(indexes, false);
}

double getExactClosedProb(Itemset is)
{
	double result;
	vector<vector<int>> targetItems;
	vector<vector<int>> candidateTargetItems;
	int pri = 0;
	for (int i = 0; i < maxItem; i++)
	{
		if (pri < (int)is.items.size() && is.items[pri] == i)
		{
			pri++;
			continue;
		}
		vector<int> v;
		v.push_back(i);
		targetItems.push_back(v);
	}
	int count = 0;
	while ((int)targetItems.size() > 0)
	{
		double sum = 0;
		for (int i = (int)targetItems.size() - 1; i >= 0; i--)
		{
			double pp = getDnf(is, targetItems[i]);
			if (pp == 0)
			{
				targetItems.erase(targetItems.begin() + i);
				continue;
			}
			sum += pp;
		}
		if (count % 2 == 0)
			result += sum;
		else
			result -= sum;
		count++;
		candidateTargetItems.clear();
		for (int j = 0; j < (int)targetItems.size() - 1; j++)
		{
			for (int k = j + 1; k < (int)targetItems.size(); k++)
			{
				bool panding = true;
				for (int p = 0; p < count - 1; p++)
				{
					if (targetItems[j][p] != targetItems[k][p])
					{
						panding = false;
						break;
					}
				}
				if (!panding)
					continue;
				vector<int> v = targetItems[j];
				v.push_back(targetItems[k].back());
				candidateTargetItems.push_back(v);
			}
		}
		targetItems.clear();
		targetItems = candidateTargetItems;
	}
	return is.frequentProb - result;
}

double getApproxClosedProb(Itemset is, double sumOfOneDnf, bool useSum)
{
	srand(time(0));
	double X = 0, Y = 0, Z = 0;

	vector<int> otherItems;
	int pri = 0;
	for (int i = 0; i < maxItem; i++)
	{
		if (pri < (int)is.items.size() && i == is.items[pri])
		{
			pri++;
			continue;
		}
		otherItems.push_back(i);
	}

	if (useSum)
		Z = sumOfOneDnf;
	else
	{
		for (int i = 0; i < (int)otherItems.size(); i++)
		{
			vector<int> v;
			v.push_back(otherItems[i]);
			Z += getDnf(is, v);
		}
	}

	double numE = 2.718281828;
	int N = 4 * (int)otherItems.size() * log(2 / delta) / pow(epsilon, 2) / log(numE);
	for (int loop = 0; loop < N; loop++)
	{
		int targetIndex = rand() % (int)otherItems.size();
		int targetItem = otherItems[targetIndex];

		//选取符合Ci的可能世界
		vector<int> indexesToDecide;
		vector<bool> appear;
		appear.resize((int)is.transactionList.size(), false);
		for (int i = 0; i < (int)is.transactionList.size(); i++)
		{
			vector<int> v;
			v.push_back(targetItem);
			if (isAppear(is.transactionList[i], v))
				indexesToDecide.push_back(i);
		}
		if ((int)indexesToDecide.size() < minSup)
			continue;
		int appearNum = 0;
		if ((int)indexesToDecide.size() == minSup)
			appearNum = minSup;
		else
			appearNum = rand() % ((int)indexesToDecide.size() - minSup) + minSup;
		bool chooseAppear = (appearNum < (int)indexesToDecide.size() / 2);
		vector<bool> choose;
		choose.resize((int)indexesToDecide.size(), !chooseAppear);
		int count = 0;
		while (count < appearNum)
		{
			int cs = rand() % (int)indexesToDecide.size();
			if (choose[cs] != chooseAppear)
			{
				choose[cs] = chooseAppear;
				count++;
			}
		}
		for (int i = 0; i < (int)indexesToDecide.size(); i++)
			appear[indexesToDecide[i]] = choose[i];

		double prtp = 1;
		for (int i = 0; i < (int)is.transactionList.size(); i++)
		{
			if (appear[i])
				prtp *= databaseProb[is.transactionList[i]];
			else
				prtp *= 1 - databaseProb[is.transactionList[i]];
		}
		Y += prtp;

		//判断其他Cj
		count = targetIndex;
		vector<bool> bs;
		bs.resize(targetIndex, true);
		for (int i = 0; i < (int)is.transactionList.size(); i++)
		{
			if (count <= 0)
				break;
			if (!appear[i])
				continue;
			int pri1 = 0, pri2 = 0;
			while (pri1 < (int)database[is.transactionList[i]]->size() && pri2 < targetIndex)
			{
				if ((*database[is.transactionList[i]])[pri1] < otherItems[pri2])
					pri1++;
				else if ((*database[is.transactionList[i]])[pri1] > otherItems[pri2])
				{
					if (bs[pri2])
					{
						bs[pri2] = false;
						count--;
					}
					pri2++;
				}
				else
				{
					pri1++;
					pri2++;
				}
			}
		}
		if (count <= 0)
			X += prtp;
	}

	if (Y == 0)
		return 0;
	return is.frequentProb - X * Z / Y;
}

void insertResult(Itemset is, int itemCount)
{
	while ((int)closedItemsets.size() < itemCount)
	{
		vector<Itemset> v;
		closedItemsets.push_back(v);
	}
	closedItemsets[itemCount - 1].push_back(is);
}

void unertainClosedItemsetGrowth(vector<Itemset> &candidateItemsets, int itemCount)
{
	for (int i = 0; i < (int)candidateItemsets.size(); i++)
	{
		//扩展
		bool needCompute = true;
		//左剪枝
		int pri = 0;
		bool panding = false;
		for (int j = 0; j < candidateItemsets[i].items.back(); j++)
		{
			if (pri < (int)candidateItemsets[i].items.size() - 1 && j == candidateItemsets[i].items[pri])
			{
				pri++;
				continue;
			}
			if ((int)oneItemsets[j].transactionList.size() < (int)candidateItemsets[i].transactionList.size())
				continue;
			int pri1 = 0, pri2 = 0;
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
		if (leftPruning && panding)
			continue;

		//右剪枝+扩展
		vector<Itemset> newCandidate;
		for (int j = candidateItemsets[i].items.back() + 1; j < maxItem; j++)
		{
			Itemset nc(candidateItemsets[i].items);
			nc.items.push_back(j);
			int pri1 = 0, pri2 = 0;
			bool panding = true;
			while (pri1 < (int)candidateItemsets[i].transactionList.size() && pri2 < (int)oneItemsets[j].transactionList.size())
			{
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
				continue;
			double pp = getFrequentProb(nc.transactionList, true);
			if (pp < minProb)
				continue;
			else
				nc.frequentProb = pp;
			newCandidate.push_back(nc);
			if (rightPruning && panding)
				break;
		}

		//递归
		unertainClosedItemsetGrowth(newCandidate, itemCount + 1);


		//判断是否为closed
		if (!needCompute)
			continue;
		
		if (candidateItemsets[i].frequentProb >= minProb && 
			candidateItemsets[i].transactionList.size() >= minSup)
		{
			//candidateItemsets[i].transactionList.clear();
			computeCount++;
			insertResult(candidateItemsets[i], itemCount);
		}

		/*应该为计算不确定闭项集程序段*/
		/*Uncertain Closed Itemsets
		 *commented by hk
		double sumOfOneDnf = 0, sumOfTwoDnf = 0;
		if (poundPruning)
		{
			double lowerPound = 0, upperPound = 0;
			vector<double> oneDnf;
			vector<vector<double>> twoDnf;
			vector<int> otherItems;
			int pri = 0;
			for (int j = 0; j < maxItem; j++)
			{
				if (pri < (int)candidateItemsets[i].items.size() && candidateItemsets[i].items[pri] == j)
				{
					pri++;
					continue;
				}
				otherItems.push_back(j);
			}
			//计算oneDnf
			oneDnf.resize((int)otherItems.size(), 0);
			for (int j = 0; j < (int)otherItems.size(); j++)
			{
				vector<int> v;
				v.push_back(otherItems[j]);
				oneDnf[j] = getDnf(candidateItemsets[i], v);
				sumOfOneDnf += oneDnf[j];
			}
			//计算twoDnf
			for (int j = 0; j < (int)otherItems.size(); j++)
			{
				vector<double> v;
				v.resize((int)otherItems.size(), 0);
				twoDnf.push_back(v);
			}
			for (int j = 0; j < (int)otherItems.size() - 1; j++)
			{
				for (int k = j + 1; k < (int)otherItems.size(); k++)
				{
					vector<int> v;
					v.push_back(otherItems[j]);
					v.push_back(otherItems[k]);
					twoDnf[j][k] = getDnf(candidateItemsets[i], v);
					twoDnf[k][j] = twoDnf[j][k];
					sumOfTwoDnf += twoDnf[j][k];
				}
			}
			//计算pound
			for (int j = 0; j < (int)otherItems.size(); j++)
			{
				if (oneDnf[j] == 0)
					continue;
				double tool = 0;
				for (int k = 0; k < (int)otherItems.size(); k++)
				{
					if (j == k)
						continue;
					tool += twoDnf[j][k];
				}
				if (oneDnf[j] + tool != 0)
					upperPound += pow(oneDnf[j], 2) / (oneDnf[j] + tool);
			}
			upperPound = candidateItemsets[i].frequentProb - upperPound;
			lowerPound = sumOfOneDnf - 2 * sumOfTwoDnf / (int)otherItems.size();
			if (lowerPound > candidateItemsets[i].frequentProb)
				lowerPound = candidateItemsets[i].frequentProb;
			lowerPound = candidateItemsets[i].frequentProb - lowerPound;
			candidateItemsets[i].lowerPound = lowerPound;
			candidateItemsets[i].upperPound = upperPound;
		}

		bool pd = true;
		if (poundPruning)
		{
			if (candidateItemsets[i].upperPound < closedLimit)
				continue;
			if (candidateItemsets[i].lowerPound == candidateItemsets[i].upperPound)
			{
				candidateItemsets[i].closedProb = candidateItemsets[i].lowerPound;
				pd = false;
			}
		}
		if (pd)
		{
			//computeCount++;
			//if (exactResult)
			//	candidateItemsets[i].closedProb = getExactClosedProb(candidateItemsets[i]);
			//else if (poundPruning)
			//	candidateItemsets[i].closedProb = getApproxClosedProb(candidateItemsets[i], sumOfOneDnf, true);
			//else
			//	candidateItemsets[i].closedProb = getApproxClosedProb(candidateItemsets[i], 0, false);
		}

		if (candidateItemsets[i].frequentProb >= minProb && 
			candidateItemsets[i].transactionList.size() >= minSup)
		{
			//candidateItemsets[i].transactionList.clear();
			computeCount++;
			insertResult(candidateItemsets[i], itemCount);
		}
		*/

	}
}

void mineUncertainClosedItemset()
{
	prepareOneItemsets();
	oneItemsets;  /*一项集集合*/
	vector<Itemset> oneCandidate = getOneCandidateItemsets();
	unertainClosedItemsetGrowth(oneCandidate, 1);
}

/* "Add by hk"
*  Function : 取两个项集的交集，用于判断包含与被包含结构
*  Parameter1 : 项集1 ， vector<int>
*  Parameter2 : 项集2 ， vector<int>
*/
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

/* "Add by hk"
*  Function : 频繁项集重排序，满足构建闭关系图的结构要求
*/
void reOrder(vector<vector<Itemset>> &c){//对挖掘得到的频繁项集进行遍历
	//结果项集顺序不发生改变，只是将二维vector变为一维，
	//同时将频繁项集的结果集进行一维遍历保存，和closedata一一对应
	int n1 = c.size(); // 频繁项集中最长项集的长度
	int n2 = 0;
	//int i2;
	for (int i1 = 0; i1 < n1; i1++){
		n2 = c[i1].size(); //长度为i1+1的项集的个数
		//循环开始之前将索引置为0
		for (int i2 = 0; i2 < n2; i2++){
			vector<int>* v = new vector<int>;
			*v = c[i1][i2].getItems();
			closedata.push_back(v);
			FPItemsts.push_back(c[i1][i2]);
		}
	}

}

/* "Add by hk"
*  Function : 构建闭关系图
*/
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

/* "Add by hk"
*  Function : 从闭关系图计概率
*/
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
	return is.frequentProb - sum;
}
/*delete contained Itemsets*/
bool insert_cmp2(Itemset current2){
	//判断待插入项集是否被包含在现有结果集中
	//true表示现有结果集中不含待插入项集，false表示现有结果集已经包含待插入数组
	int n1 = (int)MFPItemsets.size();//结果集包含的项集个数
	if (n1 == 0)        //现有结果集为空，则直接插入待插入项集
		return true;     
	int num2 = current2.getItemsSize();//待插入项集的元素个数
	vector<int> b2 = current2.getItems();//表示待插入的项集元素
	int i1 = MFPItemsets.size()-1;//索引，
	//父集只可能是结果集中项集数量大于待插入项集数量的部分
	for (i1; i1 >= 0; i1--){//遍历结果数组,再对两个项集进行比对
		int i2 = 0,j1 = 0, ct1 = 0;//i2表示结果项集中当前项集索引，j1表示待插入项集索引
		//ct1表示待插入项集中已经被包含的元素个数
		while (i2 < MFPItemsets[i1].getItemsSize() && j1 < num2){
		//退出循环的条件是此层结果项集遍历完毕或者待插入项集遍历完毕
			vector<int> a = MFPItemsets[i1].getItems();
			if (a[i2] == b2[j1]){//比较数字时候的三种情况
				ct1++;
				i2++,j1++;
			}
			else if (a[i2] < b2[j1])
				i2++;
			else
				j1++;
		}
			//if (j1 < num1)  //如果此时待插入项集遍历完毕，项集数量大于待插入项集的数量的结果集
			//return true;              //也可能存在其父集;
		if (i2 <= MFPItemsets[i1].getItemsSize() && ct1 == num2)
				//if (j1 == ct1)
				//假设存在父集，返回false；继续找，遍历完还不存在，则返回true；
				//ct等于num表示待插入项集被包含于某一项集数量大于它的项集中，返回false
				return false;
		}
	return true;
}


/* "Add by hk"
*  Function : 挖掘符合最大频繁概率的项集
*/
void select_MPFItemset(){
	for (int i_m = 0; i_m < FPItemsts.size(); i_m++){ //i_m表示索引
		//遍历FPItemsts进行最大频繁概率的计算
		FPItemsts[i_m].MaxFProb = getClosedfigProb(FPItemsts[i_m]);
		//const double EPSINON = 0.00000001;//判断double类型数据是否相等，设置精度差
		//double temp1 = FPItemsts[i_m].MaxFProb - pft;//记录当前最大频繁概率和阈值的比较
		//if (abs(temp1) <= EPSINON)
		//	MFPItemsets.push_back(FPItemsts[i_m]);
		if (FPItemsts[i_m].MaxFProb >= pft)
			MFPItemsets_t.push_back(FPItemsts[i_m]);
	}
	/*delete contained Itemsets*/
	for (int i = MFPItemsets_t.size() - 1; i >= 0; i--){
		if (insert_cmp2(MFPItemsets_t[i]))
				MFPItemsets.push_back(MFPItemsets_t[i]);
		printf("i = %d\n",i);
		}
}

/* "Add by hk"
*  ClosedItems -> MPFItemset
*/
void mine_MPFItemset(){
	reOrder(closedItemsets);//将结果项集变为一维
	maxItem1 = closedItemsets.back().back().getItemsSize();//用于迭代
	transactionCount1 = closedata.size();
	getclosedfig();
	select_MPFItemset();
}

int main(int argc, char* argv[])
{
	//inputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\u_c20d10k_10000.txt";
	//outputFilePath = "C:\\Users\\Administrator\\Desktop\\程序\\TestFromMeng\\u_c20d10k_10000_closedResult_delContained.txt";
	inputFilePath = argv[1];
	outputFilePath = argv[2];
	minSupDouble = atof(argv[3]);//支持度设置为事务数目的
	minProb = atof(argv[4]);  //频繁阈值
	pft = atof(argv[5]);      //最大概率阈值
	chernoffChecking = atoi(argv[6]);
	/*if (argc != 12)
	{
		cout << "Input error!" << endl;
		cout << "Input form: [nameOfProgram][inputFilePath(char*)][outputFilePath(char*)][minSup(double)][closedLimit(double)][delta(double)][epsilon(double)][exactResult(1 or 0)][chernoffChecking(1 or 0)][leftPruning(1 or 0)][rightPruning(1 or 0)][poundPruning(1 or 0)]" << endl;
		return 0;
	}
	try
	{
		inputFilePath = argv[1];
		outputFilePath = argv[2];
		minSupDouble = strtod(argv[3], NULL);
		closedLimit = strtod(argv[4], NULL);
		delta = strtod(argv[5], NULL);
		epsilon = strtod(argv[6], NULL);
		exactResult = atoi(argv[7]);
		chernoffChecking = atoi(argv[8]);
		leftPruning = atoi(argv[9]);
		rightPruning = atoi(argv[10]);
		poundPruning = atoi(argv[11]);
	}
	catch (...)
	{
		cout << "Input error!" << endl;
		cout << "Input form: [nameOfProgram][inputFilePath(char*)][outputFilePath(char*)][minSup(double)][closedLimit(double)][delta(double)][epsilon(double)][exactResult(1 or 0)][chernoffChecking(1 or 0)][leftPruning(1 or 0)][rightPruning(1 or 0)][poundPruning(1 or 0)]" << endl;
	}*/ 
	getDatabase();
	minSup = minSupDouble * transactionCount;
	cout << inputFilePath << endl;
	long lastTime = time(0);
	printf("Mine Uncertain Closed Item....\n");
	mineUncertainClosedItemset();
	printf("Mine MPFI...\n");
	mine_MPFItemset();//基于闭项集，挖最大概率频繁项集

	printf("Mining End!\n");
	lastTime = (long)time(0) - lastTime;
	int resultCount = 0;
	for (int i = 0; i < (int)closedItemsets.size(); i++)
		resultCount += closedItemsets[i].size();

	ofstream outfile(outputFilePath);
	int maxFp_resultCount = 0;
	maxFp_resultCount = MFPItemsets.size(); //最大频繁项集数量
	cout << "结果数量: " << resultCount;
	outfile << "结果数量: " << resultCount;
	if (resultCount > 0)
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
	cout << "最大频繁项集结果数量: " << maxFp_resultCount << endl;
	outfile << "最大频繁项集结果数量: " << maxFp_resultCount << endl;
	cout << "支持度阈值：" << minSup << " 概率阈值：" << minProb << " 最大频繁概率阈值：" << pft << endl;
	outfile << "支持度阈值：" << minSup << " 概率阈值：" << minProb<<" 最大频繁概率阈值：" << pft << endl;
	cout << "运行时间: " << lastTime << "s" << endl;
	outfile << "运行时间: " << lastTime << "s" << endl;
	HANDLE handle = GetCurrentProcess();
	PROCESS_MEMORY_COUNTERS pmc;
	GetProcessMemoryInfo(handle, &pmc, sizeof(pmc));
	cout << "最大占用内存: " << setprecision(2) << fixed << pmc.WorkingSetSize / 1024.0 / 1024.0 << "MB" << endl;
	outfile << "最大占用内存: " << setprecision(2) << fixed << pmc.WorkingSetSize / 1024.0 / 1024.0 << "MB" << endl;
	outfile << endl << "结果: " << endl;

	/*
	*  原输出闭项集的结果
	*  commented by hk
	*/
	//for (int i = 0; i < (int)closedItemsets.size(); i++)
	//{
	//	for (int j = 0; j < (int)closedItemsets[i].size(); j++)
	//		outfile << closedItemsets[i][j] << endl;
	//}

	printf("test...\n");

	for (int i = 0; i < (int)MFPItemsets.size(); i++)
	{
		cout << MFPItemsets[i] << " " << endl;
		outfile << MFPItemsets[i] << " " << endl;
	}
	outfile.close();

	return 0;
}