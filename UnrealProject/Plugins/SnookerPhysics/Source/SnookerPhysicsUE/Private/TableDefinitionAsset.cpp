#include "TableDefinitionAsset.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

bool UTableDefinitionAsset::TryToCore(Snooker::TableDefinition& OutDefinition, FString& OutError) const
{
    const FTCHARToUTF8 Utf8(*DefinitionText, DefinitionText.Len() + 1);
    const std::string Text(Utf8.Get(), Utf8.Length());
    std::string Error;
    if (!Snooker::TableDefinition::Deserialize(Text, OutDefinition, &Error))
    {
        OutError = UTF8_TO_TCHAR(Error.c_str());
        return false;
    }
    OutError.Reset();
    return true;
}

#if WITH_EDITOR
EDataValidationResult UTableDefinitionAsset::IsDataValid(FDataValidationContext& Context) const
{
    const EDataValidationResult ParentResult = Super::IsDataValid(Context);
    Snooker::TableDefinition Definition;
    FString Error;
    if (!TryToCore(Definition, Error))
    {
        Context.AddError(FText::FromString(Error));
        return EDataValidationResult::Invalid;
    }
    return CombineDataValidationResults(ParentResult, EDataValidationResult::Valid);
}
#endif
