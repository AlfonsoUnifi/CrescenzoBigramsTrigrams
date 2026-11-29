#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>
using namespace std;
int main()
{
    fstream MyFileBuf;
    MyFileBuf.open("eng_news_2025_300K-sentences.txt", ios::in);
    string line;
    int count=0;
    unordered_map<string,int> unigrams_char;
    unordered_map<string,int> bigrams_char;
    unordered_map<string,int> trigrams_char;
    unordered_map<string,int> unigrams_word;
    unordered_map<string,int> bigrams_word;
    unordered_map<string,int> trigrams_word;
    while (std::getline(MyFileBuf, line))
    {
        string clean;
        size_t tab_pos = line.find('\t');
        if (tab_pos != string::npos)
        {
            string sentence = line.substr(tab_pos + 1);
            for (int i=0;i<sentence.length();i++)
                if ((sentence[i]>='A' && sentence[i]<='Z')||(sentence[i]>='a' && sentence[i]<='z'))
                    clean += static_cast<char>(tolower(sentence[i]));
                else if (sentence[i]==' ' && !clean.empty() && clean.back() != ' ')
                    clean+=' ';
                else if (sentence[i]>='0' && sentence[i]<='9')
                    clean +=sentence[i];
            if (!clean.empty() && clean.back() == ' ')
                clean.pop_back();
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
        }
        for (int i=0;i<clean.length();++i)
        {
            unigrams_char[clean.substr(i,1)]++;
            if (i+1<clean.length())
                bigrams_char[clean.substr(i,2)]++;
            if (i+2<clean.length())
                trigrams_char[clean.substr(i,3)]++;
        }
        string prev1,prev2;
        string word;
        int wordCount=0;
        for (int i=0;i<clean.length();++i)
        {
            if (clean[i]==' '||clean[i]==clean.length()){
                if (!word.empty()){
                    wordCount++;
                    unigrams_word[word]++;
                    if (wordCount>=2)
                        bigrams_word[prev1+' '+word]++;
                    if (wordCount>=3)
                        trigrams_word[prev2+' '+prev1+' '+word]++;
                    prev2=prev1;
                    prev1=word;
                    word.clear();
                }
            }else{
                word+=clean[i];
            }
        }
        //Approccio alternativo per l'estrazione di unigram, bigram e trigram
        /*istringstream iss(clean);
        vector<string> words;
        string w;
        while (iss >> w)
        {
            words.push_back(w);
        }
        for (int i=0;i<words.size();++i)
        {
            unigrams_word[words[i]]++;
            if (i+1<words.size())
                bigrams_word[words[i]+" "+words[i+1]]++;
            if (i+2<words.size())
                trigrams_word[words[i]+" "+words[i+1]+" "+words[i+2]]++;
        }*/

        if (++count == 1)
            break;
    }
    for (const auto& pair : unigrams_char)
        cout<<"unigram char:"<<pair.first<<" count: "<<pair.second<<endl;
    for (const auto& pair : bigrams_char)
        cout<<"biagram chars:"<<pair.first<<" count: "<<pair.second<<endl;
    for (const auto& pair : trigrams_char)
        cout<<"trigram chars:"<<pair.first<<" count: "<<pair.second<<endl;
    for (const auto& pair : unigrams_word)
        cout<<"unigram word:"<<pair.first<<endl<<" count: "<<pair.second<<endl;
    for (const auto& pair : bigrams_word)
        cout<<"biagram words:"<<pair.first<<endl<<" count: "<<pair.second<<endl;
    for (const auto& pair : trigrams_word)
        cout<<"trigram words:"<<pair.first<<endl<<" count: "<<pair.second<<endl;
    MyFileBuf.close();
    return 0;
}
