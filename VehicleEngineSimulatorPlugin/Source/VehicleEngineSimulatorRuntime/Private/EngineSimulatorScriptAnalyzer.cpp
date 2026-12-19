#include "EngineSimulatorScriptAnalyzer.h"

#include "Misc/Crc.h"

namespace
{
    FString StripCommentsPreservingStrings(const FString& Line)
    {
        bool bInString = false;
        bool bEscaped = false;
        for (int32 Index = 0; Index < Line.Len(); ++Index)
        {
            const TCHAR Character = Line[Index];
            if (bEscaped)
            {
                bEscaped = false;
                continue;
            }
            if (Character == TEXT('\\') && bInString)
            {
                bEscaped = true;
                continue;
            }
            if (Character == TEXT('"'))
            {
                bInString = !bInString;
                continue;
            }
            if (!bInString && Character == TEXT('/') && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('/'))
            {
                return Line.Left(Index);
            }
        }
        return Line;
    }

    FString RemoveTrailingPunctuation(FString Value)
    {
        Value.TrimStartAndEndInline();
        while (!Value.IsEmpty() && (Value.EndsWith(TEXT(",")) || Value.EndsWith(TEXT(";"))))
        {
            Value.LeftChopInline(1);
            Value.TrimEndInline();
        }
        return Value;
    }

    FString InferValueType(const FString& RawValue)
    {
        FString Value = RawValue;
        Value.TrimStartAndEndInline();
        if (Value.IsEmpty()) return TEXT("unknown");
        if (Value == TEXT("true") || Value == TEXT("false")) return TEXT("bool");
        if (Value.StartsWith(TEXT("\""))) return TEXT("string");
        if (Value[0] == TEXT('(') || Value[0] == TEXT('{')) return TEXT("composite");
        if ((Value[0] >= TEXT('0') && Value[0] <= TEXT('9')) || Value[0] == TEXT('-') || Value[0] == TEXT('.')) return TEXT("numeric_or_expression");
        return TEXT("expression");
    }

    FString ExtractUnitName(const FString& RawValue)
    {
        const FString Marker = TEXT("units.");
        const int32 MarkerIndex = RawValue.Find(Marker, ESearchCase::IgnoreCase, ESearchDir::FromStart);
        if (MarkerIndex == INDEX_NONE) return FString();
        int32 Start = MarkerIndex + Marker.Len();
        int32 End = Start;
        while (End < RawValue.Len())
        {
            const TCHAR Character = RawValue[End];
            if (!FChar::IsAlnum(Character) && Character != TEXT('_')) break;
            ++End;
        }
        return RawValue.Mid(Start, End - Start);
    }

    bool ExtractNodeDeclaration(const FString& Line, FString& OutNodeType, FString& OutNodeName)
    {
        TArray<FString> Tokens;
        Line.ParseIntoArrayWS(Tokens);
        const int32 NodeTokenIndex = Tokens.IndexOfByPredicate([](const FString& Token)
        {
            return Token.Equals(TEXT("node"), ESearchCase::IgnoreCase);
        });
        if (NodeTokenIndex == INDEX_NONE || NodeTokenIndex + 1 >= Tokens.Num()) return false;
        OutNodeType = NodeTokenIndex > 0 ? Tokens[NodeTokenIndex - 1] : TEXT("node");
        OutNodeName = Tokens[NodeTokenIndex + 1];
        OutNodeName = OutNodeName.Replace(TEXT("{"), TEXT(""));
        OutNodeName.TrimStartAndEndInline();
        return !OutNodeName.IsEmpty();
    }

    bool ExtractParameter(const FString& Line, FEngineSimulatorScriptParameter& OutParameter)
    {
        FString Working = Line;
        Working.TrimStartAndEndInline();
        if (Working.IsEmpty()) return false;

        const int32 ColonIndex = Working.Find(TEXT(":"), ESearchCase::CaseSensitive, ESearchDir::FromStart);
        if (ColonIndex <= 0) return false;
        FString Left = Working.Left(ColonIndex);
        FString Right = Working.Mid(ColonIndex + 1);
        Left.TrimStartAndEndInline();
        Right.TrimStartAndEndInline();
        if (Left.IsEmpty() || Right.IsEmpty()) return false;

        if (Left.StartsWith(TEXT("//")) || Left.Contains(TEXT(" ")))
        {
            TArray<FString> LeftTokens;
            Left.ParseIntoArrayWS(LeftTokens);
            if (LeftTokens.Num() > 0 && LeftTokens[0].Equals(TEXT("input"), ESearchCase::IgnoreCase))
            {
                Left = LeftTokens.Num() > 1 ? LeftTokens[1] : FString();
            }
            else if (LeftTokens.Num() > 0 && LeftTokens.Last().StartsWith(TEXT("input"), ESearchCase::IgnoreCase))
            {
                Left = LeftTokens.Last().RightChop(5);
            }
            else
            {
                return false;
            }
        }
        if (Left.Contains(TEXT("(")) || Left.Contains(TEXT(")"))) return false;
        OutParameter.ParameterName = RemoveTrailingPunctuation(Left);
        OutParameter.RawValue = RemoveTrailingPunctuation(Right);
        OutParameter.ValueType = InferValueType(OutParameter.RawValue);
        OutParameter.UnitName = ExtractUnitName(OutParameter.RawValue);
        return !OutParameter.ParameterName.IsEmpty();
    }
}

FEngineSimulatorScriptAnalysis UEngineSimulatorScriptAnalyzer::AnalyzeScriptText(const FString& SourceText)
{
    FEngineSimulatorScriptAnalysis Result;
    Result.SourceHash = FString::Printf(TEXT("%08X"), FCrc::StrCrc32(*SourceText));

    TArray<FString> Lines;
    SourceText.ParseIntoArrayLines(Lines, false);
    Result.LineCount = Lines.Num();

    int32 BraceDepth = 0;
    int32 ParenthesisDepth = 0;
    int32 BracketDepth = 0;
    bool bInString = false;
    bool bEscaped = false;
    int32 ActiveNodeIndex = INDEX_NONE;
    int32 ActiveNodeBraceDepth = -1;

    for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
    {
        const int32 LineNumber = LineIndex + 1;
        const FString Line = StripCommentsPreservingStrings(Lines[LineIndex]);
        FString Trimmed = Line;
        Trimmed.TrimStartAndEndInline();
        if (Trimmed.IsEmpty()) continue;

        FString NodeType;
        FString NodeName;
        if (ExtractNodeDeclaration(Trimmed, NodeType, NodeName))
        {
            FEngineSimulatorScriptNode Node;
            Node.NodeType = NodeType;
            Node.NodeName = NodeName;
            Node.LineNumber = LineNumber;
            Result.Nodes.Add(Node);
            ActiveNodeIndex = Result.Nodes.Num() - 1;
            ActiveNodeBraceDepth = BraceDepth;
        }

        FEngineSimulatorScriptParameter Parameter;
        if (ExtractParameter(Trimmed, Parameter) && ActiveNodeIndex != INDEX_NONE && BraceDepth >= ActiveNodeBraceDepth)
        {
            Parameter.NodeName = Result.Nodes[ActiveNodeIndex].NodeName;
            Parameter.LineNumber = LineNumber;
            Result.Nodes[ActiveNodeIndex].Parameters.Add(Parameter);
            Result.Parameters.Add(Parameter);
        }

        for (int32 CharacterIndex = 0; CharacterIndex < Line.Len(); ++CharacterIndex)
        {
            const TCHAR Character = Line[CharacterIndex];
            if (bEscaped)
            {
                bEscaped = false;
                continue;
            }
            if (Character == TEXT('\\') && bInString)
            {
                bEscaped = true;
                continue;
            }
            if (Character == TEXT('"'))
            {
                bInString = !bInString;
                continue;
            }
            if (bInString) continue;
            if (Character == TEXT('{')) ++BraceDepth;
            else if (Character == TEXT('}'))
            {
                --BraceDepth;
                if (BraceDepth < 0)
                {
                    Result.Errors.Add(FString::Printf(TEXT("Unexpected closing brace at line %d."), LineNumber));
                    BraceDepth = 0;
                }
                if (ActiveNodeIndex != INDEX_NONE && BraceDepth < ActiveNodeBraceDepth)
                {
                    ActiveNodeIndex = INDEX_NONE;
                    ActiveNodeBraceDepth = -1;
                }
            }
            else if (Character == TEXT('(')) ++ParenthesisDepth;
            else if (Character == TEXT(')'))
            {
                --ParenthesisDepth;
                if (ParenthesisDepth < 0)
                {
                    Result.Errors.Add(FString::Printf(TEXT("Unexpected closing parenthesis at line %d."), LineNumber));
                    ParenthesisDepth = 0;
                }
            }
            else if (Character == TEXT('[')) ++BracketDepth;
            else if (Character == TEXT(']'))
            {
                --BracketDepth;
                if (BracketDepth < 0)
                {
                    Result.Errors.Add(FString::Printf(TEXT("Unexpected closing bracket at line %d."), LineNumber));
                    BracketDepth = 0;
                }
            }
        }
    }

    if (bInString) Result.Errors.Add(TEXT("Unterminated string literal."));
    if (BraceDepth != 0) Result.Errors.Add(FString::Printf(TEXT("Unbalanced braces: depth %d."), BraceDepth));
    if (ParenthesisDepth != 0) Result.Errors.Add(FString::Printf(TEXT("Unbalanced parentheses: depth %d."), ParenthesisDepth));
    if (BracketDepth != 0) Result.Errors.Add(FString::Printf(TEXT("Unbalanced brackets: depth %d."), BracketDepth));
    if (Result.Nodes.Num() == 0) Result.Errors.Add(TEXT("No Engine Simulator node declaration was found."));

    const TArray<FString> KnownMachineMakeToolFields = { TEXT("bore"), TEXT("stroke"), TEXT("redline"), TEXT("compression_ratio"), TEXT("cylinder_count"), TEXT("firing_order"), TEXT("turbocharger") };
    for (const FString& Field : KnownMachineMakeToolFields)
    {
        bool bFound = false;
        for (const FEngineSimulatorScriptParameter& Parameter : Result.Parameters)
        {
            if (Parameter.ParameterName.Equals(Field, ESearchCase::IgnoreCase))
            {
                bFound = true;
                break;
            }
        }
        if (!bFound) Result.UnsupportedParameters.Add(FString::Printf(TEXT("%s: no matching parameter was found in the source script"), *Field));
    }

    Result.bSyntaxValid = Result.Errors.Num() == 0;
    if (Result.UnsupportedParameters.Num() > 0)
    {
        Result.Warnings.Add(TEXT("Some Machine Make Tool fields are not represented by the source script and were not fabricated."));
    }
    return Result;
}

bool UEngineSimulatorScriptAnalyzer::HasParameter(const FEngineSimulatorScriptAnalysis& Analysis, const FString& NodeName, const FString& ParameterName)
{
    return Analysis.Parameters.ContainsByPredicate([&NodeName, &ParameterName](const FEngineSimulatorScriptParameter& Parameter)
    {
        return Parameter.NodeName.Equals(NodeName, ESearchCase::IgnoreCase) && Parameter.ParameterName.Equals(ParameterName, ESearchCase::IgnoreCase);
    });
}
