#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>
using namespace std;
int main()
{
    ///Accedo al file di testo
    fstream MyFileBuf;
    MyFileBuf.open("eng_news_2025_300K-sentences.txt", ios::in);
    string line;
    ///Instaurazione hash map per ricavare e contare glii unigrams, i bigrams e i trigrams
    int numSentence=0;
    unordered_map<string,int> unigrams_char;
    unordered_map<string,int> bigrams_char;
    unordered_map<string,int> trigrams_char;
    unordered_map<string,int> unigrams_word;
    unordered_map<string,int> bigrams_word;
    unordered_map<string,int> trigrams_word;
    ///Processo di normalizzazione del testo
    while (std::getline(MyFileBuf, line))
    {
        string clean;
        size_t tab_pos = line.find('\t'); ///Trovo il simbolo di tabulazione per eliminarlo
        if (tab_pos != string::npos)
        {
            string sentence = line.substr(tab_pos + 1);
            for (int i=0;i<sentence.length();i++)
                if ((sentence[i]>='A' && sentence[i]<='Z')||(sentence[i]>='a' && sentence[i]<='z'))
                    clean += static_cast<char>(tolower(sentence[i])); ///Rendo le maiuscole minuscole
                else if (sentence[i]==' ' && !clean.empty() && clean.back() != ' ') //Aggiungo gli spazi
                    clean+=' ';
                else if (sentence[i]>='0' && sentence[i]<='9') ///Tengo conto dei numeri
                    clean +=sentence[i];
            if (!clean.empty() && clean.back() == ' ') //Elimino eventuale spazio in fondo
                clean.pop_back();
        }
        ///Ciclo che conta gli unigrams, i bigrams e i trigrams di caratteri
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
        ///Ciclo che conta gli unigrams, i bigrams e i trigrams di parole
        for (int i=0;i<=clean.length();++i)
        {
            if (i==clean.length()||clean[i]==' '){
                if (!word.empty()){
                    wordCount++;
                    unigrams_word[word]++;
                    if (wordCount>=2)
                        bigrams_word[prev1+" "+word]++;
                    if (wordCount>=3)
                        trigrams_word[prev2+" "+prev1+" "+word]++;
                    prev2=prev1;
                    prev1=word;
                    word.clear();
                }
            }else{
                word+=clean[i];
            }
        }
        //Approccio alternativo per l'estrazione di unigrams, bigrams e trigrams di parole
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
        ///Questo if serve a testare solo determinate frasi
        if (++numSentence == 4)
            break;
    }
    //Stampo i vari unigrams,bigrams e trigrams di caratteri e parole con il loro numero di occorrenza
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
    unordered_map<string,double>cond_prob_bigram;
    unordered_map<string,double>cond_prob_trigram;
    ///Qui calcolo le probabilità condizionate di una parola dato un bigram
    for (const auto& bigrams : bigrams_word)
    {
        string temp;
        size_t pos=bigrams.first.find(' ');
        if (pos!=string::npos)
        {
            temp=bigrams.first.substr(0,pos);
            auto it=unigrams_word.find(temp);
            if (it!=unigrams_word.end()&&it->second>0)
                cond_prob_bigram[bigrams.first]=static_cast<double>(bigrams.second)/it->second;
        }
    }
    ///Calcolo le probabiltà condizionate di una parola dato un trigram
    for (const auto& trigrams : trigrams_word)
    {
        string temp;
        size_t pos=trigrams.first.rfind(' ');
        if (pos!=string::npos)
        {
            temp=trigrams.first.substr(0,pos);
            auto it=bigrams_word.find(temp);
            if (it!=bigrams_word.end()&&it->second>0)
                cond_prob_trigram[trigrams.first]=static_cast<double>(trigrams.second)/it->second;
        }
    }
    ///Stampo le prob condizionate di una parola dato un bigram
    for (const auto& probs : cond_prob_bigram)
    {
        size_t pos=probs.first.find(' ');
        string w1=probs.first.substr(0,pos);
        string w2=probs.first.substr(pos+1);
        cout<<"p("<<w2<<"|"<<w1<<")="<<probs.second<<endl;
    }
    ///Stampo le prob condizionate di una parola dato un trigram
    for (const auto& probs : cond_prob_trigram)
    {
        size_t pos=probs.first.rfind(' ');
        string prefix=probs.first.substr(0,pos);
        string w3=probs.first.substr(pos+1);
        cout<<"p("<<w3<<"|"<<prefix<<")="<<probs.second<<endl;
    }
    MyFileBuf.close();
    return 0;
}
