#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <chrono>
#include <omp.h>
#include <vector>
using namespace std;
using Clock = std::chrono::steady_clock;
int main()
{
    ///Accedo al file di testo
    fstream MyFileBuf;
    MyFileBuf.open("eng_news_2025_300K-sentences.txt", ios::in);
    string phrase;
    ///Instaurazione hash map per ricavare e contare glii unigrams, i bigrams e i trigrams
    unordered_map<string,int> unigrams_char;
    unordered_map<string,int> bigrams_char;
    unordered_map<string,int> trigrams_char;
    unordered_map<string,int> unigrams_word;
    unordered_map<string,int> bigrams_word;
    unordered_map<string,int> trigrams_word;
    string bigram_string;
    string trigrams_string;
    string prev1,prev2;
    string word;
    ///Processo di normalizzazione del testo
    string clean;
    string sentence;
    size_t tab_pos;
    vector<string>lines;
    vector<string>cleaned_lines;
    while (std::getline(MyFileBuf, phrase))
    {
        lines.push_back(phrase);
    }
    auto t0 = Clock::now();
    for (const auto & line : lines){
        clean.clear();
        tab_pos = line.find('\t'); ///Trovo il simbolo di tabulazione per eliminarlo
        if (tab_pos != string::npos)
        {
            sentence = line.substr(tab_pos + 1);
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
        cleaned_lines.push_back(std::move(clean));
        ///Questo if serve a testare solo determinate frasi
    }
    ///Ciclo che conta gli unigrams, i bigrams e i trigrams di caratteri
    auto t1 = Clock::now();
    auto elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"tempo normalizzazione dataset sequenziale: "<<elaborate_time<<endl;
    t0=std::chrono::steady_clock::now();
    for (int i=0;i<cleaned_lines.size();++i)
    {
        const string& temp=cleaned_lines[i];
        for (int j=0;j<temp.length();++j)
        {
            unigrams_char[temp.substr(j,1)]++;
            if (j+1<temp.length())
                bigrams_char[temp.substr(j,2)]++;
            if (j+2<temp.length())
                trigrams_char[temp.substr(j,3)]++;
        }
    }
    t1=std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"tempo per ricavare unigrams,bigrams e trigrams di caratteri: "<<elaborate_time<<endl;
    t0=std::chrono::steady_clock::now();
    for (int j=0;j<cleaned_lines.size();++j){
        int wordCount=0;
        prev1.clear();
        prev2.clear();
        word.clear();
        const string& temp=cleaned_lines[j];
        ///Ciclo che conta gli unigrams, i bigrams e i trigrams di parole
        for (int i=0;i<=temp.length();++i)
        {
            if (i==temp.length()||temp[i]==' '){
                if (!word.empty()){
                    wordCount++;
                    unigrams_word[word]++;
                    if (wordCount>=2)
                    {
                        bigram_string=prev1;
                        bigram_string+=' ';
                        bigram_string+=word;
                        bigrams_word[bigram_string]++;
                    }
                    if (wordCount>=3)
                    {
                        trigrams_string=prev2;
                        trigrams_string+=' ';
                        trigrams_string+=prev1;
                        trigrams_string+=' ';
                        trigrams_string+=word;
                        trigrams_word[trigrams_string]++;
                    }
                    prev2=prev1;
                    prev1=word;
                    word.clear();
                }
            }else if(temp[i]!=' '){
                word+=temp[i];
            }
        }
    }
    t1 = std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"tempo per ricavare unigrams, bigrams e trigrams di parole: "<<elaborate_time<<endl;
    //Stampo i vari unigrams,bigrams e trigrams di caratteri e parole con il loro numero di occorrenza
    int printed=0;
    for (const auto& pair : unigrams_char)
    {
        cout<<"unigram char:"<<pair.first<<" count: "<<pair.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    for (const auto& pair : bigrams_char)
    {
        cout<<"bigram char:"<<pair.first<<" count: "<<pair.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    for (const auto& pair : trigrams_char)
    {
        cout<<"trigram char:"<<pair.first<<" count: "<<pair.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    for (const auto& pair : unigrams_word)
    {
        cout<<"unigram word:"<<pair.first<<" count: "<<pair.second<<endl;
        if (++printed==10) break;

    }
    printed=0;
    for (const auto& pair : bigrams_word)
    {
        cout<<"biagram words:"<<pair.first<<endl<<" count: "<<pair.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    for (const auto& pair : trigrams_word)
    {
        cout<<"trigram words:"<<pair.first<<" count: "<<pair.second<<endl;
        if (++printed==10) break;
    }
    unordered_map<string,double>cond_prob_bigram_char;
    unordered_map<string,double>cond_prob_trigram_char;
    unordered_map<string,double>cond_prob_bigram_word;
    unordered_map<string,double>cond_prob_trigram_word;
    string temp;
    size_t pos;
    t0 = std::chrono::steady_clock::now();
    ///Qui calcolo le probabilità condizionate di un carattere dato un bigram di caratteri
    for (const auto& bigrams : bigrams_char)
    {
        temp=bigrams.first.substr(0,1);
        auto it=unigrams_char.find(temp);
        if (it!=unigrams_char.end()&&it->second>0)
            cond_prob_bigram_char[bigrams.first]=static_cast<double>(bigrams.second)/it->second;
    }
    ///Qui calcolo le probabilità condizionate di un carattere dato un trigram di caratteri
    for (const auto& trigrams : trigrams_char)
    {
        temp=trigrams.first.substr(0,2);
        auto it=bigrams_char.find(temp);
        if (it!=bigrams_char.end()&&it->second>0)
            cond_prob_trigram_char[trigrams.first]=static_cast<double>(trigrams.second)/it->second;
    }
    t1 = std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"Tempo per calcolare probabilità condizionate dei bigrams e trigrams di caratteri: "<<elaborate_time<<endl;
    t0=std::chrono::steady_clock::now();
    ///Qui calcolo le probabilità condizionate di una parola dato un bigram di parole
    for (const auto& bigrams : bigrams_word)
    {
        pos=bigrams.first.find(' ');
        if (pos!=string::npos)
        {
            temp=bigrams.first.substr(0,pos);
            auto it=unigrams_word.find(temp);
            if (it!=unigrams_word.end()&&it->second>0)
                cond_prob_bigram_word[bigrams.first]=static_cast<double>(bigrams.second)/it->second;
        }
    }
    ///Calcolo le probabiltà condizionate di una parola dato un trigram di parole
    for (const auto& trigrams : trigrams_word)
    {
        pos=trigrams.first.rfind(' ');
        if (pos!=string::npos)
        {
            temp=trigrams.first.substr(0,pos);
            auto it=bigrams_word.find(temp);
            if (it!=bigrams_word.end()&&it->second>0)
                cond_prob_trigram_word[trigrams.first]=static_cast<double>(trigrams.second)/it->second;
        }
    }
    t1=std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"Tempo per calcolare probabilità condizionate dati bigrams e trigrams di parole: "<<elaborate_time<<endl;
    string w1,w2,w3,c1,c2,c3,prefix;
    ///Stampo le prob condizionate di un carattere dato un bigram di caratteri
    cout<<"===Probabilità condizionate di un carattere dato un biagram di caratteri==="<<endl;
    printed=0;
    for (const auto& probs : cond_prob_bigram_char)
    {
        c1=probs.first.substr(0,1);
        c2=probs.first.substr(1,1);
        cout<<"p("<<c2<<"|"<<c1<<")="<<probs.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    ///Stampo le prob condizionate di un carattere dato un trigram di caratteri
    cout<<"===Probabilità condizionate di un carattere dato un trigram di caratteri==="<<endl;
    for (const auto& probs : cond_prob_trigram_char)
    {
        prefix=probs.first.substr(0,2);
        c3=probs.first.substr(2,1);
        cout<<"p("<<c3<<"|"<<prefix<<")="<<probs.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    ///Stampo le prob condizionate di una parola dato un bigram di parole
    cout<<"===Probabilità condizionate di una parola dato un bigram di parole==="<<endl;
    for (const auto& probs : cond_prob_bigram_word)
    {
        pos=probs.first.find(' ');
        w1=probs.first.substr(0,pos);
        w2=probs.first.substr(pos+1);
        cout<<"p("<<w2<<"|"<<w1<<")="<<probs.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    ///Stampo le prob condizionate di una parola dato un trigram di parole
    cout<<"===Probabilità condizionate di una parola dato un trigram di parole==="<<endl;
    for (const auto& probs : cond_prob_trigram_word)
    {
        pos=probs.first.rfind(' ');
        prefix=probs.first.substr(0,pos);
        w3=probs.first.substr(pos+1);
        cout<<"p("<<w3<<"|"<<prefix<<")="<<probs.second<<endl;
        if (++printed==10) break;
    }
    MyFileBuf.close();
    return 0;
}
