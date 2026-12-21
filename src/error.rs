use nemesis::NemesisError;

/// Crate-level Result type using `NemesisError`
pub type LonoResult<T> = Result<T, NemesisError>;

pub fn new_lono_error<S>(msg: S) -> NemesisError
where
    S: AsRef<str>,
{
    NemesisError::new("Lono error", msg.as_ref())
}
