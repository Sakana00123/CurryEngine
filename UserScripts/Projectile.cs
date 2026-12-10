// This is a generated C# script.
using CurryEngine;

public class Projectile : Behaviour
{
    [SerializeField] int damage = 10;

    public int Damage
    {
        get => damage;
    }

    // Start is called before the first frame update
    public override void Start()
    {
        
    }

    // Update is called once per frame
    public override void Update()
    {
        
    }

    public override void OnTriggerEnter(Trigger trigger)
    {
        var other = GetComponentById<Collider>(trigger.otherColliderId) ?? throw new InvalidOperationException($"Collider with ID {trigger.otherColliderId} not found.");
        Debug.Log($"Projectile collided with: {other.gameObject.name}");
        if (other != null)
        {
            Debug.Log($"Projectile collided with: {other.gameObject.name}");

            if (other.transform.Parent!.TryGetComponent<Enemy>(out Enemy enemy))
            {
                Debug.Log($"Projectile hit enemy: {enemy.gameObject.name}, dealing {damage} damage.");
                enemy.TakeDamage(damage);
                Destroy(gameObject);
            }
            else if (other.transform.TryGetComponent<Enemy>(out var e))
            {
                Debug.Log($"Projectile hit enemy: {e.gameObject.name}, dealing {damage} damage.");
                e.TakeDamage(damage);
                Destroy(gameObject);
            }
        }
        
    }
}
